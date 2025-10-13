#include "GameEngine/Registry/SparseArrayImpl.hpp"
#include "GameEngine/Registry/RegistryImpl.hpp"

// Physics Components
#include "GameEngine/Physics/Components/Physics.hpp"
#include "GameEngine/Physics/Components/Movement.hpp"
#include "GameEngine/Physics/Components/Enemy.hpp"

// Graphics Components
#include "GameEngine/Graphic/Components/hpp/Transform.hpp"
#include "GameEngine/Graphic/Components/hpp/Drawable.hpp"

// Systems
#include "GameEngine/Physics/Systems/PhysicsSystem.hpp"

#include <iostream>
#include <chrono>
#include <thread>
#include <random>

class SimpleRTypeGame {
private:
    registry gameRegistry;
    PhysicsSystem physics;
    
    // Game entities
    registry::entity_t player;
    std::vector<registry::entity_t> enemies;
    
    // Game state
    int score = 0;
    bool gameRunning = true;
    float gameTime = 0.0f;
    float enemySpawnTimer = 0.0f;
    
    // Random number generator
    std::random_device rd;
    std::mt19937 gen;
    std::uniform_real_distribution<float> yPos{50.0f, 550.0f};
    std::uniform_real_distribution<float> enemySpeed{30.0f, 80.0f};
    
public:
    SimpleRTypeGame() : gen(rd()) {
        initializeGame();
    }
    
    void initializeGame() {
        std::cout << "🚀 Initializing Simple R-Type Game..." << std::endl;
        
        createPlayer();
        
        // Create initial enemies
        for (int i = 0; i < 3; ++i) {
            createEnemy(700.0f + i * 200.0f, yPos(gen));
        }
        
        setupGameSystems();
        
        std::cout << "✅ Simple R-Type Game initialized!" << std::endl;
    }
    
    void createPlayer() {
        player = gameRegistry.spawn_entity();
        
        // Position and movement
        gameRegistry.emplace_component<PositionComponent>(player, 
            PositionComponent{50.0f, 300.0f});
        gameRegistry.emplace_component<VelocityComponent>(player, 
            VelocityComponent{0.0f, 0.0f});
        
        // Graphics
        gameRegistry.emplace_component<component::transform>(player, 
            component::transform{50.0f, 300.0f, 0.0f, 1.0f, 1.0f});
        
        component::Drawable playerDrawable;
        playerDrawable.texturePath = "assets/player.gif";
        playerDrawable.tint = {255, 255, 255, 255};
        playerDrawable.visible = true;
        playerDrawable.layer = 2;
        playerDrawable.hasTextureRect = false;
        gameRegistry.emplace_component<component::Drawable>(player, playerDrawable);
        
        // Game logic components
        gameRegistry.emplace_component<LifeComponent>(player, LifeComponent{3});
        
        std::cout << "✅ Player created at (50, 300)" << std::endl;
    }
    
    void createEnemy(float x, float y) {
        auto enemy = gameRegistry.spawn_entity();
        enemies.push_back(enemy);
        
        // Position and movement (moving left)
        gameRegistry.emplace_component<PositionComponent>(enemy, 
            PositionComponent{x, y});
        gameRegistry.emplace_component<VelocityComponent>(enemy, 
            VelocityComponent{-enemySpeed(gen), 0.0f});
        
        // Graphics
        gameRegistry.emplace_component<component::transform>(enemy, 
            component::transform{x, y, 0.0f, 1.0f, 1.0f});
        
        component::Drawable enemyDrawable;
        enemyDrawable.texturePath = "assets/enemy.png";
        enemyDrawable.tint = {255, 100, 100, 255};
        enemyDrawable.visible = true;
        enemyDrawable.layer = 1;
        enemyDrawable.hasTextureRect = false;
        gameRegistry.emplace_component<component::Drawable>(enemy, enemyDrawable);
        
        // Game logic components
        gameRegistry.emplace_component<LifeComponent>(enemy, LifeComponent{2});
        gameRegistry.emplace_component<ComputerComponent>(enemy, ComputerComponent{});
        
        std::cout << "✅ Enemy created at (" << x << ", " << y << ")" << std::endl;
    }
    
    void setupGameSystems() {
        // Movement and rendering system
        gameRegistry.add_system([this](registry& reg) {
            auto& positions = reg.get_components<PositionComponent>();
            auto& transforms = reg.get_components<component::transform>();
            
            size_t maxSize = std::min(positions.size(), transforms.size());
            
            for (size_t i = 0; i < maxSize; ++i) {
                if (positions.has(i) && transforms.has(i)) {
                    auto& pos = positions[i];
                    auto& transform = transforms[i];
                    
                    // Keep entities in bounds
                    if (pos.x < -100) {
                        // Remove off-screen entities
                        reg.kill_entity(i);
                        enemies.erase(std::remove(enemies.begin(), enemies.end(), i), enemies.end());
                        continue;
                    }
                    
                    // Sync transform with position
                    transform._x = pos.x;
                    transform._y = pos.y;
                }
            }
        });
        
        // Simple enemy AI system
        gameRegistry.add_system([this](registry& reg) {
            auto& positions = reg.get_components<PositionComponent>();
            auto& velocities = reg.get_components<VelocityComponent>();
            auto& computers = reg.get_components<ComputerComponent>();
            
            size_t maxSize = std::min(std::min(positions.size(), velocities.size()), computers.size());
            
            for (size_t i = 0; i < maxSize; ++i) {
                if (positions.has(i) && velocities.has(i) && computers.has(i)) {
                    auto& pos = positions[i];
                    auto& vel = velocities[i];
                    
                    // Simple AI: slight homing behavior
                    if (gameRegistry.get_components<PositionComponent>().has(player)) {
                        auto& playerPos = gameRegistry.get_components<PositionComponent>()[player];
                        
                        float yDiff = playerPos.y - pos.y;
                        if (std::abs(yDiff) > 20.0f) {
                            vel.vy = (yDiff > 0) ? 15.0f : -15.0f;
                        } else {
                            vel.vy = 0.0f;
                        }
                    }
                }
            }
        });
        
        // Player movement demo
        gameRegistry.add_system([this](registry& reg) {
            if (reg.get_components<VelocityComponent>().has(player)) {
                auto& vel = reg.get_components<VelocityComponent>()[player];
                
                static float time = 0.0f;
                time += 0.016f;
                
                // Sine wave movement
                vel.vy = std::sin(time * 1.5f) * 30.0f;
                vel.vx = 0.0f;
            }
        });
        
        std::cout << "✅ Game systems configured" << std::endl;
    }
    
    void updateSpawning(float deltaTime) {
        enemySpawnTimer += deltaTime;
        
        // Spawn new enemies every 3 seconds
        if (enemySpawnTimer >= 3.0f) {
            createEnemy(850.0f, yPos(gen));
            enemySpawnTimer = 0.0f;
        }
    }
    
    void updateGameState() {
        // Display game status
        static float statusTimer = 0.0f;
        statusTimer += 0.016f;
        
        if (statusTimer >= 2.0f) {
            std::cout << "📊 Score: " << score << " | Time: " << (int)gameTime 
                     << "s | Enemies: " << enemies.size() << std::endl;
            statusTimer = 0.0f;
        }
        
        // Simple scoring
        score += 1; // Score increases over time
    }
    
    void gameLoop() {
        std::cout << "\n🎮 Starting Simple R-Type Game Loop..." << std::endl;
        std::cout << "Game runs automatically for demonstration" << std::endl;
        std::cout << "Press Ctrl+C to stop\n" << std::endl;
        
        auto lastTime = std::chrono::high_resolution_clock::now();
        
        while (gameRunning) {
            auto currentTime = std::chrono::high_resolution_clock::now();
            float deltaTime = std::chrono::duration<float>(currentTime - lastTime).count();
            lastTime = currentTime;
            
            gameTime += deltaTime;
            
            // 1. Update physics (movement)
            physics.update(gameRegistry, deltaTime);
            
            // 2. Run game logic systems
            gameRegistry.run_systems();
            
            // 3. Spawn new entities
            updateSpawning(deltaTime);
            
            // 4. Update game state
            updateGameState();
            
            // Target 60 FPS
            std::this_thread::sleep_for(std::chrono::milliseconds(16));
            
            // Stop after 20 seconds for demo
            if (gameTime > 20.0f) {
                gameRunning = false;
                std::cout << "\n🎉 Demo completed after 20 seconds!" << std::endl;
            }
        }
        
        std::cout << "\n📊 FINAL STATISTICS:" << std::endl;
        std::cout << "  • Final Score: " << score << std::endl;
        std::cout << "  • Enemies Created: " << enemies.size() << std::endl;
        std::cout << "  • Game Time: " << gameTime << " seconds" << std::endl;
    }
    
    void printGameInfo() {
        std::cout << "\n🎮 SIMPLE R-TYPE GAME DEMONSTRATION" << std::endl;
        std::cout << "====================================" << std::endl;
        std::cout << "Using your physics systems:" << std::endl;
        std::cout << "  • PhysicsSystem - Entity movement and physics" << std::endl;
        std::cout << "  • Entity Component System - Game architecture" << std::endl;
        std::cout << "\nGame Features:" << std::endl;
        std::cout << "  • Player ship with sine-wave movement" << std::endl;
        std::cout << "  • Enemy ships with simple AI" << std::endl;
        std::cout << "  • Dynamic enemy spawning" << std::endl;
        std::cout << "  • Automatic cleanup of off-screen entities" << std::endl;
        std::cout << "====================================" << std::endl;
    }
};

int main() {
    try {
        SimpleRTypeGame game;
        game.printGameInfo();
        game.gameLoop();
        
        return 0;
        
    } catch (const std::exception& e) {
        std::cerr << "❌ Game Error: " << e.what() << std::endl;
        return 1;
    } catch (...) {
        std::cerr << "❌ Unknown game error" << std::endl;
        return 1;
    }
}
