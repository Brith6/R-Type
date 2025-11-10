#include "SpawnSystem.hpp"

SpawnSystem::SpawnSystem(registry& registry)
    : _registry(registry)
    , _enemy_spawn_rate(0.5f) 
    , _difficulty(1.0f)
    , _time_since_last_enemy(0.0f)
    , _rng(std::random_device{}())
    , _y_dist(50.0f, 1000.0f)  
{
    std::cout << "[SPAWN_SYSTEM] Initialized" << std::endl;
}

void SpawnSystem::update(float deltaTime) {
    _time_since_last_enemy += deltaTime;
    float spawn_interval = 1.0f / _enemy_spawn_rate;
    
    if (_time_since_last_enemy >= spawn_interval) {
        float y = _y_dist(_rng);
        spawnEnemy(1920.0f, y);
        _time_since_last_enemy = 0.0f;
    }
}

size_t SpawnSystem::spawnEnemy(float x, float y) {
    size_t enemy = _registry.spawn_entity();
    float speed = -200.0f * _difficulty;
    int hp = 1;  // 1 HP par ennemi (tué en 1 balle)
    int dmg = 1;  // Les ennemis font 1 dégât pour que le joueur survive 3 hits
    
    _registry.emplace_component<PositionComponent>(enemy, PositionComponent{x, y});
    _registry.emplace_component<VelocityComponent>(enemy, VelocityComponent{speed, 0.0f});
    _registry.emplace_component<HealthComponent>(enemy, HealthComponent{hp});
    _registry.emplace_component<DamageComponent>(enemy, DamageComponent{dmg});
    
    std::cout << "[SPAWN_SYSTEM] Enemy #" << enemy << " spawned at (" 
              << x << ", " << y << ") - HP:" << hp << " DMG:" << dmg 
              << std::endl;
    
    return enemy;
}

size_t SpawnSystem::spawnPowerup(float x, float y)
{
    size_t powerup = _registry.spawn_entity();
    _registry.emplace_component<PositionComponent>(powerup, PositionComponent{x, y});
    _registry.emplace_component<VelocityComponent>(powerup, VelocityComponent{-100.0f, 0.0f});
    std::cout << "[SPAWN_SYSTEM] Powerup #" << powerup << " spawned" << std::endl;
    
    return powerup;
}

extern "C" 
{
    void *Creat_Spawn_system(void *registry_ptr) {
        auto* reg = static_cast<registry*>(registry_ptr);
        return new SpawnSystem(*reg);
    }
    void SpawnSystem_update(void *system, float deltaTime) {
        auto *spawn_sys = static_cast<SpawnSystem*>(system);
        return spawn_sys->update(deltaTime);
    }
}