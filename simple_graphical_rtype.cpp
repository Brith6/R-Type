#include "GameEngine/Registry/SparseArrayImpl.hpp"
#include "GameEngine/Registry/RegistryImpl.hpp"

// Physics Components
#include "GameEngine/Physics/Components/Physics.hpp"
#include "GameEngine/Physics/Components/Movement.hpp"
#include "GameEngine/Physics/Components/Enemy.hpp"

// Graphics Components
#include "GameEngine/Graphic/Components/hpp/Transform.hpp"
#include "GameEngine/Graphic/Components/hpp/Drawable.hpp"

// Graphics Backend
#include "GameEngine/Graphic/back_lib/SFMLBackend.hpp"

// Systems
#include "GameEngine/Physics/Systems/PhysicsSystem.hpp"

#include <iostream>
#include <chrono>
#include <thread>
#include <random>
#include <memory>

// External functions from render system
extern "C" void set_graphics_backend(graphics::IGraphicsBackend* backend);
extern "C" void register_systems(registry& reg);

class SimpleGraphicalRType {
private:
    registry gameRegistry;
    PhysicsSystem physics;
    std::unique_ptr<graphics::SFMLBackend> graphicsBackend;
    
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
    std::uniform_real_distribution<float> yPos{50.0f, 500.0f};
    std::uniform_real_distribution<float> enemySpeed{50.0f, 120.0f};
    
public:
    SimpleGraphicalRType() : gen(rd()) {
        initializeGraphics();
        initializeGame();
    }
    
    ~SimpleGraphicalRType() {
        if (graphicsBackend) {
            graphicsBackend->shutdown();
        }
    }
    
    void initializeGraphics() {
        std::cout << "🎨 Initializing Graphics..." << std::endl;
        
        // Create SFML backend
        graphicsBackend = std::make_unique<graphics::SFMLBackend>();
        
        // Initialize window
        graphicsBackend->init(800, 600, "Simple R-Type Game");
        
        // Set the backend for the render system
        set_graphics_backend(graphicsBackend.get());
        
        // Register the render system
        register_systems(gameRegistry);
        
        std::cout << "✅ Graphics initialized successfully!" << std::endl;
    }
    
    void initializeGame() {
        std::cout << "🚀 Initializing Simple R-Type Game..." << std::endl;
        
        // Create player
        createPlayer();
        
        // Create initial enemies
        for (int i = 0; i < 3; ++i) {
            createEnemy(700.0f + i * 150.0f, yPos(gen));
        }
        
        // Setup game systems
        setupGameSystems();
        
        std::cout << "✅ Simple R-Type Game initialized!" << std::endl;
    }
    
    void createPlayer() {
        player = gameRegistry.spawn_entity();
        
        // Position components
        gameRegistry.emplace_component<PositionComponent>(player, 
            PositionComponent{100.0f, 300.0f});
        gameRegistry.emplace_component<VelocityComponent>(player, 
            VelocityComponent{0.0f, 0.0f});
        
        // Graphics components
        gameRegistry.emplace_component<component::transform>(player, 
            component::transform{100.0f, 300.0f, 0.0f, 2.0f, 2.0f}); // Larger scale
        
        component::Drawable playerDrawable;
        playerDrawable.texturePath = "assets/player.gif";
        playerDrawable.tint = {255, 255, 255, 255};
        playerDrawable.visible = true;
        playerDrawable.layer = 2;
        playerDrawable.hasTextureRect = false;
        gameRegistry.emplace_component<component::Drawable>(player, playerDrawable);
        
        std::cout << "✅ Player created at (100, 300)" << std::endl;
    }
    
    void createEnemy(float x, float y) {
        auto enemy = gameRegistry.spawn_entity();
        enemies.push_back(enemy);
        
        // Position and movement
        gameRegistry.emplace_component<PositionComponent>(enemy, 
            PositionComponent{x, y});
        gameRegistry.emplace_component<VelocityComponent>(enemy, 
            VelocityComponent{-enemySpeed(gen), 0.0f});
        
        // Graphics components
        gameRegistry.emplace_component<component::transform>(enemy, 
            component::transform{x, y, 0.0f, 1.5f, 1.5f}); // Medium scale
        
        component::Drawable enemyDrawable;
        enemyDrawable.texturePath = "assets/enemy.png";
        enemyDrawable.tint = {255, 100, 100, 255}; // Red tint for enemies
        enemyDrawable.visible = true;
        enemyDrawable.layer = 1;
        enemyDrawable.hasTextureRect = false;
        gameRegistry.emplace_component<component::Drawable>(enemy, enemyDrawable);
        
        // Game logic components
        gameRegistry.emplace_component<ComputerComponent>(enemy, ComputerComponent{});
        
        std::cout << "✅ Enemy created at (" << x << ", " << y << ")" << std::endl;
    }
    
    void setupGameSystems() {
        // Position synchronization system
        gameRegistry.add_system([this](registry& reg) {
            auto& positions = reg.get_components<PositionComponent>();
            auto& transforms = reg.get_components<component::transform>();
            
            size_t maxSize = std::min(positions.size(), transforms.size());
            
            for (size_t i = 0; i < maxSize; ++i) {
                if (positions.has(i) && transforms.has(i)) {
                    auto& pos = positions[i];
                    auto& transform = transforms[i];
                    
                    // Keep entities in bounds
                    pos.x = std::max(0.0f, std::min(750.0f, pos.x));
                    pos.y = std::max(0.0f, std::min(550.0f, pos.y));
                    
                    // Sync transform with position
                    transform._x = pos.x;
                    transform._y = pos.y;
                }
            }
        });
        
        // Player movement system (automatic demo)
        gameRegistry.add_system([this](registry& reg) {
            if (!reg.get_components<VelocityComponent>().has(player)) return;
            
            auto& vel = reg.get_components<VelocityComponent>()[player];
            
            static float time = 0.0f;
            time += 0.016f;
            
            // Sine wave movement for player
            vel.vy = std::sin(time * 2.0f) * 80.0f;
            vel.vx = std::sin(time * 0.5f) * 20.0f; // Slight horizontal drift
        });
        
        // Enemy AI system
        gameRegistry.add_system([this](registry& reg) {
            auto& positions = reg.get_components<PositionComponent>();
            auto& velocities = reg.get_components<VelocityComponent>();
            auto& computers = reg.get_components<ComputerComponent>();
            
            size_t maxSize = std::min(std::min(positions.size(), velocities.size()), computers.size());
            
            for (size_t i = 0; i < maxSize; ++i) {
                if (positions.has(i) && velocities.has(i) && computers.has(i)) {
                    auto& pos = positions[i];
                    auto& vel = velocities[i];
                    
                    // Simple AI: slight vertical oscillation
                    static float enemyTime = 0.0f;
                    enemyTime += 0.016f;
                    vel.vy = std::sin(enemyTime * 2.0f + i) * 30.0f;
                }
            }
        });
        
        // Cleanup and respawn system
        gameRegistry.add_system([this](registry& reg) {
            auto& positions = reg.get_components<PositionComponent>();
            
            for (size_t i = 0; i < positions.size(); ++i) {
                if (positions.has(i)) {
                    auto& pos = positions[i];
                    
                    // Respawn enemies that went off screen
                    if (pos.x < -50.0f) {
                        pos.x = 850.0f;
                        pos.y = yPos(gen);
                    }
                }
            }
        });
        
        // Collision detection system
        gameRegistry.add_system([this](registry& reg) {
            static float collisionCheckTimer = 0.0f;
            collisionCheckTimer += 0.016f;
            
            if (collisionCheckTimer >= 0.2f) { // Check collisions every 0.2 seconds
                checkCollisions(reg);
                collisionCheckTimer = 0.0f;
            }
        });
        
        std::cout << "✅ Game systems configured" << std::endl;
    }
    
    void checkCollisions(registry& reg) {
        if (!reg.get_components<PositionComponent>().has(player)) return;
        
        auto& playerPos = reg.get_components<PositionComponent>()[player];
        auto& positions = reg.get_components<PositionComponent>();
        auto& computers = reg.get_components<ComputerComponent>();
        
        size_t maxSize = std::min(positions.size(), computers.size());
        
        for (size_t i = 0; i < maxSize; ++i) {
            if (positions.has(i) && computers.has(i)) {
                auto& enemyPos = positions[i];
                
                float distance = std::sqrt(
                    (playerPos.x - enemyPos.x) * (playerPos.x - enemyPos.x) +
                    (playerPos.y - enemyPos.y) * (playerPos.y - enemyPos.y)
                );
                
                if (distance < 60.0f) {
                    std::cout << "💥 COLLISION! Player hit Enemy " << i 
                             << " (distance: " << (int)distance << ")" << std::endl;
                    
                    score += 100;
                    
                    // Respawn enemy at new position
                    enemyPos.x = 850.0f;
                    enemyPos.y = yPos(gen);
                }
            }
        }
    }
    
    void updateSpawning(float deltaTime) {
        enemySpawnTimer += deltaTime;
        
        // Spawn new enemies every 4 seconds
        if (enemySpawnTimer >= 4.0f) {
            createEnemy(850.0f, yPos(gen));
            enemySpawnTimer = 0.0f;
        }
    }
    
    void updateGameState() {
        // Update score
        score += 1;
        
        // Display status
        static float statusTimer = 0.0f;
        statusTimer += 0.016f;
        
        if (statusTimer >= 3.0f) {
            std::cout << "📊 Score: " << score << " | Enemies: " << enemies.size() 
                     << " | Time: " << (int)gameTime << "s" << std::endl;
            statusTimer = 0.0f;
        }
    }
    
    void gameLoop() {
        std::cout << "\n🎮 Starting Simple Graphical R-Type Game Loop..." << std::endl;
        std::cout << "Window: 800x600 | Movement: Automatic for demo" << std::endl;
        std::cout << "Close the window to stop\n" << std::endl;
        
        auto lastTime = std::chrono::high_resolution_clock::now();
        
        while (gameRunning && graphicsBackend && graphicsBackend->isOpen()) {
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
            
            // Stop after 45 seconds for demo
            if (gameTime > 45.0f) {
                gameRunning = false;
                std::cout << "\n🎉 Demo completed after 45 seconds!" << std::endl;
            }
        }
        
        std::cout << "\n📊 FINAL STATISTICS:" << std::endl;
        std::cout << "  • Final Score: " << score << std::endl;
        std::cout << "  • Enemies Active: " << enemies.size() << std::endl;
        std::cout << "  • Game Time: " << gameTime << " seconds" << std::endl;
    }
    
    void printGameInfo() {
        std::cout << "\n🎮 SIMPLE GRAPHICAL R-TYPE GAME" << std::endl;
        std::cout << "===============================" << std::endl;
        std::cout << "Using your complete system:" << std::endl;
        std::cout << "  • PhysicsSystem - Entity movement and physics" << std::endl;
        std::cout << "  • RenderSystem - SFML graphics rendering" << std::endl;
        std::cout << "  • ECS Architecture - Component management" << std::endl;
        std::cout << "\nGame Features:" << std::endl;
        std::cout << "  • Real-time graphics with SFML" << std::endl;
        std::cout << "  • Player ship with sine-wave movement" << std::endl;
        std::cout << "  • Enemy ships with AI movement" << std::endl;
        std::cout << "  • Collision detection with scoring" << std::endl;
        std::cout << "  • Dynamic enemy spawning and respawning" << std::endl;
        std::cout << "===============================" << std::endl;
    }
};

int main() {
    try {
        SimpleGraphicalRType game;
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
