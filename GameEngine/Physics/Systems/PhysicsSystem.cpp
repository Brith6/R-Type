// #include "PhysicsSystem.h"
#include "PhysicsSystem.hpp"
#include "../../Registry/Registry.hpp"
#include "../../Registry/View.hpp"
#include "../Components/Physics.hpp"
#include "../Components/Movement.hpp"
#include <algorithm>

void PhysicsSystem::update(registry &r, float deltaTime) {
    // 1. Appliquer les forces (gravité) pour modifier la vélocité.
    // 2. Mettre à jour les positions en fonction de la vélocité.
    // 3. Appliquer les contraintes (limites) pour corriger les positions.
    applyGravity(r, deltaTime);
    updateMovement(r, deltaTime);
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
            if (outOfBounds && bound.behavior == BoundaryBehavior::DIE) {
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
        case BoundaryBehavior::DIE:
            break;
        // case BoundaryBehavior::BOUNCE:
        //     // Implémentation future
        //     break;
        // case BoundaryBehavior::WRAP:
        //     // Implémentation future
        //     break;
    }
}

namespace physics_sys {
    void physics_system(registry &r, float deltaTime) {
        PhysicsSystem ps;
        // const float deltaTime = 0.016f;
        ps.update(r, deltaTime);
    }
}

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