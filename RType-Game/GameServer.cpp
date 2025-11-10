#include "GameServer.hpp"
#include <iostream>
#include <cmath>

GameServer::GameServer()
    : _game_over(false)
    , _score(0)
    , _elapsed_time(0.0f)
    , _last_enemy_spawn(0.0f)
    , _enemy_spawn_interval(2.0f)  // Spawn enemy every 2 seconds
{
    std::cout << "[GAME_SERVER] Initializing..." << std::endl;
    
    // Register components in registry
    _registry.register_components<PositionComponent>();
    _registry.register_components<VelocityComponent>();
    _registry.register_components<HealthComponent>();
    _registry.register_components<DamageComponent>();
    _registry.register_components<Controllable>();
    _registry.register_components<BulletOwner>();
    _registry.register_components<CollisionCooldownComponent>();  // Pour éviter les dégâts multiples
    
    std::cout << "[GAME_SERVER] Components registered" << std::endl;
    
    // Create systems (NO SFML DEPENDENCY!)
    _movement_system = std::make_unique<PhysicsSystem>();
    _collision_system = std::make_unique<CollisionSystem>(_registry);
    _shooter_system = std::make_unique<ShooterSystem>(_registry);
    _spawn_system = std::make_unique<SpawnSystem>(_registry);
    
    std::cout << "[GAME_SERVER] Systems created" << std::endl;
    std::cout << "[GAME_SERVER] Ready!" << std::endl;
}

size_t GameServer::createPlayer(uint8_t playerId) {
    std::cout << "[GAME_SERVER] Creating player entity for ID " 
              << (int)playerId << std::endl;
    
    // Create entity
    size_t entity = _registry.spawn_entity();
    
    // Add components
    _registry.emplace_component<PositionComponent>(entity, PositionComponent{100.0f, 300.0f});
    _registry.emplace_component<VelocityComponent>(entity, VelocityComponent{0.0f, 0.0f});
    _registry.emplace_component<HealthComponent>(entity, HealthComponent{3});  // 3 vies par joueur
    _registry.emplace_component<Controllable>(entity, Controllable{playerId});
    
    // Store mapping
    _player_entities[playerId] = entity;
    
    std::cout << "[GAME_SERVER] Player " << (int)playerId 
              << " spawned at entity #" << entity << " with 3 lives" << std::endl;
    
    return entity;
}

void GameServer::removePlayer(uint8_t playerId) {
    auto it = _player_entities.find(playerId);
    if (it != _player_entities.end()) {
    _registry.kill_entity(it->second);
        _player_entities.erase(it);
        
        std::cout << "[GAME_SERVER] Player " << (int)playerId 
                  << " removed" << std::endl;
    }
}

size_t GameServer::getPlayerEntity(uint8_t playerId) const {
    auto it = _player_entities.find(playerId);
    return (it != _player_entities.end()) ? it->second : 0;
}

bool GameServer::hasPlayer(uint8_t playerId) const {
    return _player_entities.find(playerId) != _player_entities.end();
}

void GameServer::processPlayerInput(uint8_t playerId, uint8_t inputFlags) {
    std::cerr << "[DEBUG] processPlayerInput ENTRY for player=" << (int)playerId << std::endl;
    std::cerr.flush();
    
    auto it = _player_entities.find(playerId);
    if (it == _player_entities.end()) {
        std::cerr << "[GAME_SERVER] WARNING: Player " << (int)playerId
                  << " has no entity!" << std::endl;
        return;
    }
    size_t entity = it->second;
    
    std::cerr << "[DEBUG] Found entity=" << entity << " for player=" << (int)playerId << std::endl;
    std::cerr.flush();
    
    // Get velocity component
    try {
        std::cerr << "[DEBUG] About to call get_components<VelocityComponent>()" << std::endl;
        std::cerr.flush();
        
        auto vel = _registry.get_components<VelocityComponent>().get_ptr(entity);
        
        std::cerr << "[DEBUG] get_components returned, checking pointer..." << std::endl;
        std::cerr.flush();
        if (!vel) {
            std::cout << "[DEBUG] VelocityComponent not found on entity " << entity << std::endl;
            return;
        }
        
        std::cout << "[DEBUG] VelocityComponent found, updating velocity" << std::endl;
    
        // Movement speed (pixels per second)
        const float SPEED = 300.0f;
        
        // Parse input flags (5 bits: UP DOWN LEFT RIGHT SHOOT)
        vel->vx = 0.0f;
        vel->vy = 0.0f;
    
    if (inputFlags & 0x01) {  // UP
        vel->vy = -SPEED;
    }
    if (inputFlags & 0x02) {  // DOWN
        vel->vy = SPEED;
    }
    if (inputFlags & 0x04) {  // LEFT
        vel->vx = -SPEED;
    }
    if (inputFlags & 0x08) {  // RIGHT
        vel->vx = SPEED;
    }
    if (inputFlags & 0x10) {  // SHOOT
        // Call shooter system with player ID
        if (_shooter_system) {
            _shooter_system->shoot(entity, playerId);
        }
    }
    
    // Defensive: sanitize velocity values to avoid corrupted floats
    if (!std::isfinite(vel->vx)) vel->vx = 0.0f;
    if (!std::isfinite(vel->vy)) vel->vy = 0.0f;

    // Clamp velocities to reasonable bounds (protects from corrupted inputs)
    if (vel->vx > SPEED) vel->vx = SPEED;
    if (vel->vx < -SPEED) vel->vx = -SPEED;
    if (vel->vy > SPEED) vel->vy = SPEED;
    if (vel->vy < -SPEED) vel->vy = -SPEED;

    // Debug (can be removed)
    if (inputFlags != 0) {
        std::cout << "[GAME_SERVER] Player " << (int)playerId 
                  << " input: vx=" << vel->vx << " vy=" << vel->vy 
                  << " shoot=" << ((inputFlags & 0x10) ? "YES" : "NO") 
                  << std::endl;
    }
    
    } catch (const std::exception& e) {
        std::cerr << "[GAME_SERVER] ERROR in processPlayerInput: " << e.what() << std::endl;
        std::cerr << "[GAME_SERVER] Player: " << (int)playerId << " Entity: " << entity << std::endl;
    }
}

void GameServer::update(float deltaTime) {
    std::cerr << "[DEBUG] GameServer::update() ENTRY dt=" << deltaTime << std::endl;
    std::cerr.flush();
    
    if (_game_over) return;
    
    _elapsed_time += deltaTime;
    
    // 1. MOVEMENT SYSTEM (physics)
    std::cerr << "[DEBUG] About to call movement_system->update()" << std::endl;
    std::cerr.flush();
    if (_movement_system) {
        _movement_system->update(_registry, deltaTime);
    }
    std::cerr << "[DEBUG] movement_system->update() completed" << std::endl;
    std::cerr.flush();
    
    // 2. COLLISION SYSTEM
    std::cerr << "[DEBUG] About to call collision_system->update()" << std::endl;
    std::cerr.flush();
    if (_collision_system) {
        _collision_system->update(deltaTime);  // Pass deltaTime pour le cooldown
        
        std::cerr << "[DEBUG] collision_system->update() completed" << std::endl;
        std::cerr.flush();
        
        // Check if collisions killed players (Game Over if any player dies)
        for (auto& [playerId, entity] : _player_entities) {
            std::cerr << "[DEBUG] Checking health for player " << (int)playerId << " entity " << entity << std::endl;
            std::cerr.flush();
            auto health = _registry.get_components<HealthComponent>().get_ptr(entity);
            if (health && health->hp <= 0) {
                std::cout << "[GAME_SERVER] ========================================" << std::endl;
                std::cout << "[GAME_SERVER] GAME OVER! Player " << (int)playerId 
                          << " died (0 lives remaining)!" << std::endl;
                std::cout << "[GAME_SERVER] ========================================" << std::endl;
                _game_over = true;
            } else if (health) {
                std::cout << "[GAME_SERVER] Player " << (int)playerId 
                          << " HP: " << health->hp << "/3" << std::endl;
            }
        }
    }
    
    // 3. SPAWN SYSTEM
    if (_spawn_system) {
        _spawn_system->update(deltaTime);
    }
    
    // 4. ENEMY SPAWNING
    if (_elapsed_time - _last_enemy_spawn > _enemy_spawn_interval) {
        spawnEnemy();
        _last_enemy_spawn = _elapsed_time;
        
        // Increase difficulty over time
        if (_enemy_spawn_interval > 0.5f) {
            _enemy_spawn_interval -= 0.05f;
        }
    }
    
    // 5. CLEANUP dead entities
    // No explicit cleanup API; entities/components are reset via kill_entity and sparse arrays
    
    // Debug every 5 seconds (optional)
    static float debug_timer = 0.0f;
    debug_timer += deltaTime;
    if (debug_timer >= 5.0f) {
        std::cout << "[GAME_SERVER] Tick OK" << std::endl;
        debug_timer = 0.0f;
    }
}

void GameServer::spawnEnemy() {
    size_t entity = _registry.spawn_entity();
    
    // Random Y position (between 50 and 550)
    float y = 50.0f + (rand() % 500);
    
    _registry.emplace_component<PositionComponent>(entity, PositionComponent{1920.0f, y});
    _registry.emplace_component<VelocityComponent>(entity, VelocityComponent{-200.0f, 0.0f});
    _registry.emplace_component<HealthComponent>(entity, HealthComponent{1});  // 1 HP - tué en 1 balle
    _registry.emplace_component<DamageComponent>(entity, DamageComponent{1});  // 1 dégât - joueur survit 3 hits
    
    std::cout << "[GAME_SERVER] Enemy spawned at y=" << y << std::endl;
    
    _score += 10;  // Score for surviving
}

void GameServer::checkGameOver() {
    // Check if all players are dead
    bool allDead = true;
    for (auto& [playerId, entity] : _player_entities) {
        auto health = _registry.get_components<HealthComponent>().get_ptr(entity);
        if (health && health->hp > 0) {
            allDead = false;
            break;
        }
    }
    
    if (allDead) {
        _game_over = true;
        std::cout << "[GAME_SERVER] GAME OVER! Final score: " 
                  << _score << std::endl;
    }
}
