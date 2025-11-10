#pragma once
#include <cmath>
#include <iostream>
#include "GameEngine/Registry/Registry.hpp"
#include "RType-Game/Components/Position.hpp"
#include "RType-Game/Components/Health.hpp"
#include "RType-Game/Components/Damage.hpp"
#include "RType-Game/Components/BulletOwner.hpp"
#include "RType-Game/Components/Controllable.hpp"

class CollisionSystem {
public:
    explicit CollisionSystem(registry &r) : _r(r) {}

    void update(float /*dt*/) {
        auto &positions = _r.get_components<Position>();
        auto &healths = _r.get_components<Health>();
        auto &damages = _r.get_components<Damage>();
        auto &bulletOwners = _r.get_components<BulletOwner>();
        auto &controllables = _r.get_components<Controllable>();

        const float R = 32.f; // radius
        const std::size_t N = positions.size();
        for (std::size_t i = 0; i < N; ++i) {
            auto posA = positions.get_ptr(i);
            auto hpA = healths.get_ptr(i);
            if (!posA || !hpA) continue;
            
            for (std::size_t j = i + 1; j < N; ++j) {
                auto posB = positions.get_ptr(j);
                auto dmgB = damages.get_ptr(j);
                if (!posB || !dmgB) continue;
                
                // Check for friendly fire (bullet owner vs player)
                auto bulletOwnerB = bulletOwners.get_ptr(j);
                auto playerA = controllables.get_ptr(i);
                
                // If entity j is a bullet with owner and entity i is a player
                if (bulletOwnerB && playerA) {
                    if (bulletOwnerB->player_id == playerA->playerId) {
                        // Skip collision - friendly fire prevention
                        std::cout << "[COLLISION] Prevented friendly fire: bullet from player " 
                                  << (int)bulletOwnerB->player_id << " vs player " 
                                  << (int)playerA->playerId << std::endl;
                        // Still destroy bullet to avoid it flying forever
                        _r.remove_component<Position>(_r.entity_from_index(j));
                        _r.remove_component<Damage>(_r.entity_from_index(j));
                        continue;
                    }
                }
                
                float dx = posA->x - posB->x;
                float dy = posA->y - posB->y;
                float dist = std::sqrt(dx * dx + dy * dy);
                if (dist < R * 2) {
                    hpA->current -= dmgB->value;
                    std::cout << "[COLLISION] Entity " << i << " hit by " << j
                              << " (-" << dmgB->value << " HP)" << std::endl;
                    // simple: delete projectile by erasing its components
                    _r.remove_component<Position>(_r.entity_from_index(j));
                    _r.remove_component<Damage>(_r.entity_from_index(j));
                }
            }
        }
    }

private:
    registry &_r;
};
