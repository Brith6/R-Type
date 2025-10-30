#pragma once
#include <iostream>
#include "GameEngine/Registry/Registry.hpp"
#include "RType-Game/Components/Position.hpp"
#include "RType-Game/Components/Velocity.hpp"
#include "RType-Game/Components/Damage.hpp"

class ShooterSystem {
public:
    explicit ShooterSystem(registry &r) : _r(r) {}

    void shoot(std::size_t shooterEntity) {
        auto pos = _r.get_components<Position>().get_ptr(shooterEntity);
        if (!pos) return;
        std::size_t bullet = _r.spawn_entity();
        _r.emplace_component<Position>(bullet, Position{pos->x + 50.f, pos->y});
        _r.emplace_component<Velocity>(bullet, Velocity{800.f, 0.f});
        _r.emplace_component<Damage>(bullet, Damage{25});
        std::cout << "[SHOOTER] Bullet fired from entity " << shooterEntity << "\n";
    }

private:
    registry &_r;
};
