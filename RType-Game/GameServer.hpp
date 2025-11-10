#pragma once

#include "GameEngine/Registry/Registry.hpp"
#include "GameEngine/Physics/Components/Physics.hpp"
#include "GameEngine/Physics/Components/Movement.hpp"
#include "GameEngine/Physics/Components/Collider.hpp"
#include "GameEngine/Physics/Systems/PhysicsSystem.hpp"
#include "GameEngine/Physics/Systems/CollisionSystem.hpp"
#include "GameEngine/Physics/Systems/ShooterSystem.hpp"
#include "RType-Game/Components/Controllable.hpp"
#include "RType-Game/Components/BulletOwner.hpp"
#include "RType-Game/Systems/SpawnSystem.hpp"
#include <memory>
#include <chrono>
#include <map>

class GameServer {
public:
    GameServer();
    ~GameServer() = default;
    
    // Main loop
    void update(float deltaTime);
    
    // Entity management
    size_t createPlayer(uint8_t playerId);
    void removePlayer(uint8_t playerId);
    size_t getPlayerEntity(uint8_t playerId) const;
    bool hasPlayer(uint8_t playerId) const;
    
    // Input processing (from network)
    void processPlayerInput(uint8_t playerId, uint8_t inputFlags);
    
    // State access
    registry& getRegistry() { return _registry; }
    const registry& getRegistry() const { return _registry; }
    
    // Game state
    bool isGameOver() const { return _game_over; }
    uint32_t getScore() const { return _score; }
    
private:
    // Core ECS
    registry _registry;
    
    // Systems (MUST NOT use SFML)
    std::unique_ptr<PhysicsSystem> _movement_system;
    std::unique_ptr<CollisionSystem> _collision_system;
    std::unique_ptr<ShooterSystem> _shooter_system;
    std::unique_ptr<SpawnSystem> _spawn_system;
    
    // Player mapping
    std::map<uint8_t, size_t> _player_entities;  // playerId -> entity index
    
    // Game state
    bool _game_over;
    uint32_t _score;
    float _elapsed_time;
    
    // Spawn timing
    float _last_enemy_spawn;
    float _enemy_spawn_interval;
    
    // Internal methods
    void spawnEnemy();
    void checkGameOver();
};