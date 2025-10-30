#pragma once
#include "GameEngine/Registry/Registry.hpp"
#include "RType-Game/Components/Position.hpp"
#include "RType-Game/Components/Velocity.hpp"

class MovementSystem {
public:
    explicit MovementSystem(registry &r) : _r(r) {}

    void update(float dt) {
        auto &positions = _r.get_components<Position>();
        auto &velocities = _r.get_components<Velocity>();
        const std::size_t maxN = std::max(positions.size(), velocities.size());
        for (std::size_t i = 0; i < maxN; ++i) {
            auto pos = positions.get_ptr(i);
            auto vel = velocities.get_ptr(i);
            if (!pos || !vel) continue;
            pos->x += vel->vx * dt;
            pos->y += vel->vy * dt;
            // Simple clamps to a 1920x1080 area
            if (pos->x < 0) pos->x = 0;
            if (pos->x > 1920) pos->x = 1920;
            if (pos->y < 0) pos->y = 0;
            if (pos->y > 1080) pos->y = 1080;
        }
    }

private:
    registry &_r;
};
