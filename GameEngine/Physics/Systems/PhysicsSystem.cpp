// #include "PhysicsSystem.h"
#include "PhysicsSystem.hpp"
#include "../../Registry/Registry.hpp"
#include "../../Registry/View.hpp"
#include "../Components/Physics.hpp"
#include "../Components/Movement.hpp"
#include <algorithm>

/**
 * @brief Met à jour la physique de toutes les entités dans le registre.
 * 
 * Cette méthode applique les mises à jour de rotation, de gravité et de mouvement
 * aux entités qui possèdent les composants nécessaires.
 * 
 * @param r Le registre contenant les entités et leurs composants.
 * @param deltaTime Le temps écoulé depuis la dernière mise à jour (en secondes).
 */
void PhysicsSystem::update(registry &r, float deltaTime) {
    // L'ordre pour la logique de la frame
    updateRotation(r, deltaTime); // 1. Mettre à jour les angles
    applyGravity(r, deltaTime);     // 2. Appliquer les forces
    updateMovement(r, deltaTime); // 3. Mettre à jour les positions
}

/**
 * @brief Met à jour l'angle de rotation de toutes les entités concernées.
 */
void PhysicsSystem::updateRotation(registry &r, float deltaTime) {
    view<RotationComponent, AngularVelocityComponent> rotatingEntities(r);

    for (auto entity : rotatingEntities) {
        auto& rot = r.get_components<RotationComponent>()[entity];
        const auto& angVel = r.get_components<AngularVelocityComponent>()[entity];

        rot.angle += angVel.speed * deltaTime;

        // Normaliser l'angle pour le garder entre 0 et 360
        while (rot.angle >= 360.0f)
            rot.angle -= 360.0f;
        while (rot.angle < 0.0f)
            rot.angle += 360.0f;
    }
}
/**
 * @brief Applique la force de gravité aux entités concernées.
 */
void PhysicsSystem::applyGravity(registry &r, float deltaTime) {
    view <VelocityComponent, GravityComponent> gravityView(r);
    for (auto entity : gravityView) {
        auto& vel = r.get_components<VelocityComponent>()[entity];
        const auto& grav = r.get_components<GravityComponent>()[entity];

        vel.vx += grav.fx * deltaTime;
        vel.vy += grav.fy * deltaTime;
    }
}
/**
 * @brief Met à jour la position de toutes les entités mobiles.
 */
void PhysicsSystem::updateMovement(registry &r, float deltaTime) {
    view <PositionComponent, VelocityComponent> movementView(r);
    std::vector<registry::entity_t> entitiesToRemove;

    for (auto entity : movementView) {
        if (r.get_components<RigidbodyComponent>().has(entity) && 
            r.get_components<RigidbodyComponent>()[entity].type == PhysicsType::STATIC) {
            continue;
        }
        auto& pos = r.get_components<PositionComponent>()[entity];
        auto& vel = r.get_components<VelocityComponent>()[entity];

        if (r.get_components<AccelerationComponent>().has(entity)) {
            auto& acc = r.get_components<AccelerationComponent>()[entity];
            vel.vx += acc.ax * deltaTime;
            vel.vy += acc.ay * deltaTime;
        }

        const float friction = 0.98f;
        vel.vx *= friction;
        vel.vy *= friction;

        pos.x += vel.vx * deltaTime;
        pos.y += vel.vy * deltaTime;

        if (r.get_components<BoundaryComponent>().has(entity)) {
            auto& bound = r.get_components<BoundaryComponent>()[entity];
            bool outOfBounds = (pos.x < bound.minX || pos.x > bound.maxX ||
                pos.y < bound.minY || pos.y > bound.maxY);
            if (outOfBounds && bound.behavior == BoundaryBehavior::DESTROY) {
                entitiesToRemove.push_back(entity);
                continue;
            }
            handleBoundary(pos, vel, bound);
        }
    }
    for (auto entity : entitiesToRemove)
        r.kill_entity(entity);
}
/**
 * @brief Applique une règle de comportement de limite à une entité.
 */
void PhysicsSystem::handleBoundary(PositionComponent &pos, VelocityComponent &vel, BoundaryComponent &bound) {
    (void)vel;
    switch (bound.behavior) {
        case BoundaryBehavior::STOP:
            pos.x = std::clamp(pos.x, bound.minX, bound.maxX);
            pos.y = std::clamp(pos.y, bound.minY, bound.maxY);
            break;
        case BoundaryBehavior::BOUNCE:
            if (pos.x < bound.minX) {
                pos.x = bound.minX;
                vel.vx = -vel.vx;
            } else if (pos.x > bound.maxX) {
                pos.x = bound.maxX;
                vel.vx = -vel.vx;
            }
            if (pos.y < bound.minY) {
                pos.y = bound.minY;
                vel.vy = -vel.vy;
            } else if (pos.y > bound.maxY) {
                pos.y = bound.maxY;
                vel.vy = -vel.vy;
            }
            break;
        case BoundaryBehavior::WRAP:
            if (pos.x < bound.minX)
                pos.x = bound.maxX;
            else if (pos.x > bound.maxX)
                pos.x = bound.minX;
            if (pos.y < bound.minY)
                pos.y = bound.maxY;
            else if (pos.y > bound.maxY)
                pos.y = bound.minY;
            break;
        case BoundaryBehavior::DESTROY:
            break;
    }
}


namespace physics_sys {
    /**
     * @brief Système de physique global à appeler dans la boucle principale.
     * 
     * @param r Le registre contenant les entités et leurs composants.
     * @param deltaTime Le temps écoulé depuis la dernière mise à jour (en secondes).
     */
    void physics_system(registry &r, float deltaTime) {
        static PhysicsSystem ps;
        ps.update(r, deltaTime);
    }
}

/**
 * @brief Fonction d'enregistrement du système de physique.
 * 
 * Cette fonction est appelée pour enregistrer le système de physique dans le registre.
 * 
 * @param r Le registre dans lequel enregistrer le système.
 */
extern "C" void register_system(registry &r)
{
    (void)r;
    // r.add_system(physics_sys::physics_system); // Commenté - appelé directement dans main
    return;
}