#include "../../Registry/Registry.hpp"
#include "../Components/Collider.hpp"
#include <chrono>
#include <iostream>
#include <cstdint>

class ShooterSystem {
public:
    ShooterSystem(registry& registry);
    ~ShooterSystem() = default;
    void shoot(size_t shooterEntity, uint8_t owner_id = 255);

    void setBulletSpeed(float speed) { _bullet_speed = speed; }
    void setBulletDamage(int damage) { _bullet_damage = damage; }
    void setFireRate(float ratePerSecond) { _fire_rate = ratePerSecond; }
    
private:
    registry& _registry;
    
    float _bullet_speed;
    int _bullet_damage;
    float _fire_rate;
    
    std::map<size_t, std::chrono::steady_clock::time_point> _last_shot;
    
    bool canShoot(size_t entity);
};