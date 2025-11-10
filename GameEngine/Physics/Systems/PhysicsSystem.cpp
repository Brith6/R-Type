#include "PhysicsSystem.hpp"
#include "../../Registry/Registry.hpp"
#include "../../Registry/View.hpp"
#include "../Components/Physics.hpp"
#include "../Components/Movement.hpp"
#include <algorithm>

void PhysicsSystem::update(registry &r, float deltaTime) {
    applyGravity(r, deltaTime);
    updateMovement(r, deltaTime);
}

void PhysicsSystem::applyGravity(registry &r, float deltaTime) {
    // Check if GravityComponent is registered before using it
    try {
        view <VelocityComponent, GravityComponent> gravityView(r);
        for (auto entity : gravityView) {
            auto& vel = r.get_components<VelocityComponent>()[entity];
            const auto& grav = r.get_components<GravityComponent>()[entity];

            vel.vx += grav.fx * deltaTime;
            vel.vy += grav.fy * deltaTime;
        }
    } catch (const std::runtime_error&) {
        // GravityComponent not registered - skip gravity (headless server mode)
        return;
    }
}

void PhysicsSystem::updateMovement(registry &r, float deltaTime) {
    view <PositionComponent, VelocityComponent> movementView(r);
    std::vector<registry::entity_t> entitiesToRemove;

    for (auto entity : movementView) {
        // Check if RigidbodyComponent exists before using it
        try {
            // Ignorer les entités STATIC
            if (r.get_components<RigidbodyComponent>().has(entity) && 
                r.get_components<RigidbodyComponent>()[entity].type == PhysicsType::STATIC) {
                continue;
            }
        } catch (const std::runtime_error&) {
            // RigidbodyComponent not registered - skip check (headless mode)
        }
        
        auto& pos = r.get_components<PositionComponent>()[entity];
        auto& vel = r.get_components<VelocityComponent>()[entity];

        // Appliquer l'accélération si elle existe
        try {
            if (r.get_components<AccelerationComponent>().has(entity)) {
                auto& acc = r.get_components<AccelerationComponent>()[entity];
                vel.vx += acc.ax * deltaTime;
                vel.vy += acc.ay * deltaTime;
            }
        } catch (const std::runtime_error&) {
            // AccelerationComponent not registered - skip (headless mode)
        }

        // Appliquer la friction UNIQUEMENT si l'entité a de la gravité
        // (c'est-à-dire qu'elle est affectée par les forces)
        try {
            if (r.get_components<GravityComponent>().has(entity)) {
                const float friction = 0.98f;
                vel.vx *= friction;
                vel.vy *= friction;
            }
        } catch (const std::runtime_error&) {
            // GravityComponent not registered - skip friction (headless mode)
        }

        // Mettre à jour la position
        pos.x += vel.vx * deltaTime;
        pos.y += vel.vy * deltaTime;

        // Gérer les limites
        try {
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
        } catch (const std::runtime_error&) {
            // BoundaryComponent not registered - skip boundaries (headless mode)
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
        case BoundaryBehavior::DIE:
            break;
    }
}

namespace physics_sys {
    void physics_system(registry &r, float deltaTime) {
        PhysicsSystem ps;
        ps.update(r, deltaTime);
    }
}

extern "C" void register_system(registry &r)
{
    return;
}

extern "C" {
    void* create_physics_system() {
        return new PhysicsSystem();
    }

    void destroy_physics_system(void* system) {
        delete static_cast<PhysicsSystem*>(system);
    }

    void physics_system_update(void* system, void* registry_ptr, float deltaTime) {
        if (!system || !registry_ptr) return;
        
        auto* physics_sys = static_cast<PhysicsSystem*>(system);
        auto* reg = static_cast<registry*>(registry_ptr);
        physics_sys->update(*reg, deltaTime);
    }
}
