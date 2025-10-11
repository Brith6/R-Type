#pragma once
#include "../Components/Collider.hpp"


bool CollideSystem::checkCollision(PositionComponent aPos, ColliderComponent aCol, PositionComponent bPos, ColliderComponent bCol) {
    return (aPos.x < bPos.x + bCol.width &&
        aPos.x + aCol.width > bPos.x &&
        aPos.y < bPos.y + bCol.height &&
        aPos.y + aCol.height > bPos.y);
}

void CollideSystem::collision_system(registry &r)
{
    auto& positions = r.get_components<PositionComponent>();
    auto& colliders = r.get_components<ColliderComponent>();
    auto& damages   = r.get_components<DamageComponent>();
    auto& healths   = r.get_components<HealthComponent>();

    view<PositionComponent, ColliderComponent> entityView(r);
    for (auto entityA : entityView) {
        if (!damages.has(entityA)) continue;
        auto& posA = positions[entityA];
        auto&  colA = colliders[entityA];
        for (auto entityB : entityView) {
            if (entityA == entityB || !healths.has(entityB)) continue;
            auto& posB = positions[entityB];
            auto& colB = colliders[entityB];
            if (checkCollision(posA, colA, posB, colB)) {
                healths[entityB].hp = healths[entityB].hp - damages[entityA].amount;
                if (healths[entityB].hp <= 0) {
                    r.kill_entity(entityB);
                }
            }
        }
    }
}

extern "C" {
    void* create_collide_system() {
        return new CollideSystem();
    }
    void destroy_collide_system(void* system) {
        delete static_cast<CollideSystem*>(system);
    }
    void collide_system_update(void* system, void* registry_ptr) {
        auto* collide_sys = static_cast<CollideSystem*>(system);
        auto* reg = static_cast<registry*>(registry_ptr);
        collide_sys->collision_system(*reg);
    }
}
