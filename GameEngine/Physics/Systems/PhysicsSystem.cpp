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
    // 1. Appliquer les forces (gravité) pour modifier la vélocité.
    // 2. Mettre à jour les positions en fonction de la vélocité.
    // 3. Appliquer les contraintes (limites) pour corriger les positions.
    applyGravity(r, deltaTime);
    updateMovement(r, deltaTime);
}

void PhysicsSystem::applyGravity(registry &r, float deltaTime) {
    view <VelocityComponent, GravityComponent> gravityView(r);
    for (auto entity : gravityView) {
        auto& vel = r.get_components<VelocityComponent>()[entity];
        const auto& grav = r.get_components<GravityComponent>()[entity];

        vel.vx += grav.fx * deltaTime;
        vel.vy += grav.fy * deltaTime;
    }
}

void PhysicsSystem::updateMovement(registry &r, float deltaTime) {
    view <PositionComponent, VelocityComponent> movementView(r);
    std::vector<registry::entity_t> entitiesToRemove;

    for (auto entity : movementView) {
        // Ignorer les entités STATIC
        if (r.get_components<RigidbodyComponent>().has(entity) && 
            r.get_components<RigidbodyComponent>()[entity].type == PhysicsType::STATIC) {
            continue;
        }
        
        auto& pos = r.get_components<PositionComponent>()[entity];
        auto& vel = r.get_components<VelocityComponent>()[entity];

        // Appliquer l'accélération si elle existe
        if (r.get_components<AccelerationComponent>().has(entity)) {
            auto& acc = r.get_components<AccelerationComponent>()[entity];
            vel.vx += acc.ax * deltaTime;
            vel.vy += acc.ay * deltaTime;
        }

        // Appliquer la friction UNIQUEMENT si l'entité a de la gravité
        // (c'est-à-dire qu'elle est affectée par les forces)
        if (r.get_components<GravityComponent>().has(entity)) {
            const float friction = 0.98f;
            vel.vx *= friction;
            vel.vy *= friction;
        }

        // Mettre à jour la position
        pos.x += vel.vx * deltaTime;
        pos.y += vel.vy * deltaTime;

        // Gérer les limites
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
        PhysicsSystem ps;
        // const float deltaTime = 0.016f;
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
    // r.add_system(physics_sys::physics_system); // Commenté - appelé directement dans main
    return;
}

// extern "C" {
//     SYSTEM_EXPORT void* create_system() {
//         return new PhysicsSystem();
//     }
//     SYSTEM_EXPORT void destroy_system(void* system) {
//         delete static_cast<PhysicsSystem*>(system);
//     }
//     SYSTEM_EXPORT void update_system(void* system, registry &registry, float deltaTime) {
//         if (system)
//             static_cast<PhysicsSystem*>(system)->update(registry, deltaTime);
//     }
// }