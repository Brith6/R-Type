#pragma once
#include <cmath>
#include <iostream>
#include "GameEngine/Registry/Registry.hpp"
#include "RType-Game/Components/Position.hpp"
#include "RType-Game/Components/Health.hpp"
#include "RType-Game/Components/Damage.hpp"

class CollisionSystem {
public:
    explicit CollisionSystem(registry &r) : _r(r) {}

    void update(float /*dt*/) {
        auto &positions = _r.get_components<Position>();
        auto &healths = _r.get_components<Health>();
        auto &damages = _r.get_components<Damage>();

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
                float dx = posA->x - posB->x;
                float dy = posA->y - posB->y;
                float dist = std::sqrt(dx * dx + dy * dy);
                if (dist < R * 2) {
                    hpA->current -= dmgB->value;
                    std::cout << "[COLLISION] Entity " << i << " hit by " << j
                              << " (-" << dmgB->value << " HP)\n";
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
