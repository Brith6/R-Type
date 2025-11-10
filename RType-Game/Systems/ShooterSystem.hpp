#pragma once
#include <iostream>
#include <cstdint>
#include "GameEngine/Registry/Registry.hpp"
#include "GameEngine/Physics/Components/Physics.hpp"  // PositionComponent, VelocityComponent, etc.
#include "RType-Game/Components/BulletOwner.hpp"

class ShooterSystem {
public:
    explicit ShooterSystem(registry &r) : _r(r) {}

    void shoot(std::size_t shooterEntity, uint8_t owner_id = 255) {
        auto pos = _r.get_components<PositionComponent>().get_ptr(shooterEntity);
        if (!pos) return;
        
        std::size_t bullet = _r.spawn_entity();
        _r.emplace_component<PositionComponent>(bullet, PositionComponent{pos->x + 50.f, pos->y});
        _r.emplace_component<VelocityComponent>(bullet, VelocityComponent{800.f, 0.f});
        _r.emplace_component<DamageComponent>(bullet, DamageComponent{1});  // 1 dégât par balle
        _r.emplace_component<BulletOwner>(bullet, BulletOwner{owner_id});
        
        std::cout << "[SHOOTER] Bullet fired from entity " << shooterEntity 
                  << " (owner=" << (int)owner_id << ")" << std::endl;
    }

private:
    registry &_r;
};
