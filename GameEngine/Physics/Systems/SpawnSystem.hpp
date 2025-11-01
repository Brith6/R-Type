#include "../../Registry/Registry.hpp"
#include "../Components/Collider.hpp"
#include <random>
#include <iostream>

/**
 * @brief Advanced spawn system for enemies and powerups
 */
class SpawnSystem {
public:
    SpawnSystem(registry& registry);
    ~SpawnSystem() = default;
    
    void update(float deltaTime);
    
    // Manual spawning
    size_t spawnEnemy(float x, float y);
    size_t spawnPowerup(float x, float y);
    
    // Configuration
    void setEnemySpawnRate(float rate) { _enemy_spawn_rate = rate; }
    void setDifficulty(float multiplier) { _difficulty = multiplier; }
    
private:
    registry& _registry;
    
    // Spawn rates
    float _enemy_spawn_rate;  // Enemies per second
    float _difficulty;        // Multiplier for HP/damage
    
    // Timing
    float _time_since_last_enemy;
    
    // Random
    std::mt19937 _rng;
    std::uniform_real_distribution<float> _y_dist;
};