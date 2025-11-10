// GameEngine/Physics/Systems/ShooterSystem.cpp
#include "ShooterSystem.hpp"
#include "../../../RType-Game/Components/BulletOwner.hpp"

ShooterSystem::ShooterSystem(registry& registry)
    : _registry(registry)
    , _bullet_speed(800.0f)
    , _bullet_damage(25)
    , _fire_rate(5.0f)  // 5 bullets/sec = 200ms cooldown
{
    std::cout << "[SHOOTER_SYSTEM] Initialized (speed=" << _bullet_speed 
              << ", damage=" << _bullet_damage << ", rate=" << _fire_rate 
              << "/s)" << std::endl;
}

void ShooterSystem::shoot(size_t shooterEntity, uint8_t owner_id) {
    // Check cooldown
    if (!canShoot(shooterEntity)) {
        return;  // Too soon!
    }
    
    // Get shooter position
    auto &pos = _registry.get_components<PositionComponent>();
    if (!pos.has(shooterEntity)) {
        std::cerr << "[SHOOTER_SYSTEM] ERROR: Entity " << shooterEntity 
                  << " has no Position!" << std::endl;
        return;
    }
    
    size_t bullet = _registry.spawn_entity();
    
    // Bullet spawns slightly ahead of shooter
    PositionComponent bulletPos = {pos[shooterEntity].x + 40.0f, pos[shooterEntity].y};
    VelocityComponent bulletVel = {_bullet_speed, 0.0f};
    DamageComponent bulletDamage = {_bullet_damage};
    BulletOwner bulletOwner(owner_id);
    
    this->_registry.emplace_component<PositionComponent>(bullet, bulletPos);
    this->_registry.emplace_component<VelocityComponent>(bullet, bulletVel);
    this->_registry.emplace_component<DamageComponent>(bullet, bulletDamage);
    this->_registry.emplace_component<BulletOwner>(bullet, bulletOwner);
    
    // Update cooldown
    _last_shot[shooterEntity] = std::chrono::steady_clock::now();
    
    std::cout << "[SHOOTER] Bullet fired from entity " << shooterEntity 
              << " (owner=" << (int)owner_id << ")" << std::endl;
}

bool ShooterSystem::canShoot(size_t entity) {
    auto it = _last_shot.find(entity);
    if (it == _last_shot.end()) {
        return true;  // First shot
    }
    
    auto now = std::chrono::steady_clock::now();
    auto elapsed = std::chrono::duration<float>(now - it->second).count();
    
    float cooldown = 1.0f / _fire_rate;  // Seconds between shots
    
    return (elapsed >= cooldown);
}

extern "C" {
    void* create_shoot_system(void* registry_ptr) {
        auto* reg = static_cast<registry*>(registry_ptr);
        return new ShooterSystem(*reg);
    }
    void destroy_shoot_system(void* system) {
        delete static_cast<ShooterSystem*>(system);
    }
    void shoot_system_update(void* system, size_t shooterEntity) {
        auto* shoot_sys = static_cast<ShooterSystem*>(system);
        return shoot_sys->shoot(shooterEntity);
    }
    const char* get_plugin_name() {
        return "ShootSystem";
    }
}