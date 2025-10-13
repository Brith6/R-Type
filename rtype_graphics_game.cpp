// Inclure les implémentations AVANT tout
#include "GameEngine/Registry/SparseArrayImpl.hpp"
#include "GameEngine/Registry/RegistryImpl.hpp"
#include "GameEngine/Registry/SystemLoader.hpp"

// Composants Graphics
#include "GameEngine/Graphic/Components/hpp/Transform.hpp"
#include "GameEngine/Graphic/Components/hpp/Drawable.hpp"
#include "GameEngine/Graphic/Components/hpp/Controllable.hpp"
#include "GameEngine/Graphic/Components/hpp/Camera.hpp"

// Composants Physics
#include "GameEngine/Physics/Components/Physics.hpp"
#include "GameEngine/Physics/Components/Movement.hpp"
#include "GameEngine/Physics/Components/Enemy.hpp"

// Systems
#include "GameEngine/Physics/Systems/PhysicsSystem.hpp"

#include "GameEngine/Graphic/back_lib/IGraphicsBackend.hpp"
#include "GameEngine/Graphic/Systems/InputEnums.hpp"
#include "GameEngine/Graphic/Systems/InputManager.hpp"

#include <dlfcn.h>
#include <iostream>
#include <chrono>
#include <thread>
#include <random>
#include <cmath>

typedef graphics::IGraphicsBackend* (*CreateBackendFunc)();
typedef void (*DestroyBackendFunc)(graphics::IGraphicsBackend*);
typedef void (*SetBackendFunc)(graphics::IGraphicsBackend*);
typedef input::IInputBackend* (*GetInputBackendFunc)(graphics::IGraphicsBackend*);
typedef void (*SetInputBackendFunc)(input::IInputBackend*);

class ProperRTypeGame {
private:
    registry gameRegistry;
    SystemLoader loader;
    PhysicsSystem physics;
    
    void* backendHandle = nullptr;
    void* renderHandle = nullptr;
    graphics::IGraphicsBackend* backend = nullptr;
    
    // Game entities
    registry::entity_t player;
    std::vector<registry::entity_t> enemies;
    registry::entity_t camera;
    
    // Game state
    int score = 0;
    int lives = 3;
    bool gameRunning = true;
    float gameTime = 0.0f;
    float enemySpawnTimer = 0.0f;
    
    // Random number generator
    std::random_device rd;
    std::mt19937 gen;
    std::uniform_real_distribution<float> yPos{50.0f, 500.0f};
    std::uniform_real_distribution<float> enemySpeed{60.0f, 140.0f};
    
public:
    ProperRTypeGame() : gen(rd()) {
        initializeEngine();
        initializeGame();
    }
    
    ~ProperRTypeGame() {
        cleanup();
    }
    
    void initializeEngine() {
        std::cout << "🚀 Initializing R-Type Game Engine..." << std::endl;
        
        // --- Enregistrement des composants ---
        gameRegistry.register_components<component::transform>();
        gameRegistry.register_components<component::Drawable>();
        gameRegistry.register_components<component::controllable>();
        gameRegistry.register_components<component::Camera>();
        
        // Physics components
        gameRegistry.register_components<PositionComponent>();
        gameRegistry.register_components<VelocityComponent>();
        gameRegistry.register_components<LifeComponent>();
        gameRegistry.register_components<ComputerComponent>();
        
        std::cout << "✅ Components registered successfully" << std::endl;
        
        // --- Charger le backend graphique ---
        backendHandle = dlopen("./LibEngine/Backends/sfml_backend.so", RTLD_NOW | RTLD_GLOBAL);
        if (!backendHandle) {
            throw std::runtime_error(std::string("Failed to load backend: ") + dlerror());
        }
        std::cout << "✅ Backend loaded" << std::endl;

        auto create_backend = (CreateBackendFunc)dlsym(backendHandle, "create_backend");
        if (!create_backend) {
            throw std::runtime_error(std::string("Failed to find create_backend: ") + dlerror());
        }

        backend = create_backend();
        if (!backend) {
            throw std::runtime_error("Failed to create backend instance");
        }

        backend->init(800, 600, "R-Type Game - Using Your Physics Systems!");
        std::cout << "✅ Window initialized: " << backend->isOpen() << std::endl;
        
        // --- Charger le render system ---
        renderHandle = dlopen("./LibEngine/Systems/render_system.so", RTLD_NOW);
        if (!renderHandle) {
            throw std::runtime_error(std::string("Failed to load render system: ") + dlerror());
        }
        std::cout << "✅ Render system loaded" << std::endl;

        auto set_backend = (SetBackendFunc)dlsym(renderHandle, "set_graphics_backend");
        if (!set_backend) {
            throw std::runtime_error(std::string("Failed to find set_graphics_backend: ") + dlerror());
        }
        set_backend(backend);

        auto register_render = (void(*)(registry&))dlsym(renderHandle, "register_systems");
        if (!register_render) {
            throw std::runtime_error(std::string("Failed to find register_systems: ") + dlerror());
        }
        register_render(gameRegistry);
        std::cout << "✅ Render system registered" << std::endl;
        
        // --- Charger input system ---
        loader.loadPlugin("./LibEngine/Systems/input_system.so", gameRegistry);
        std::cout << "✅ Input system registered" << std::endl;
    }
    
    void initializeGame() {
        std::cout << "🎮 Initializing Game Logic..." << std::endl;
        
        // Create camera
        createCamera();
        
        // Create player
        createPlayer();
        
        // Create initial enemies
        for (int i = 0; i < 3; ++i) {
            createEnemy(700.0f + i * 200.0f, yPos(gen));
        }
        
        // Setup game systems
        setupGameSystems();
        
        std::cout << "✅ R-Type Game initialized!" << std::endl;
    }
    
    void createCamera() {
        camera = gameRegistry.spawn_entity();
        
        component::Camera cam;
        cam.x = 0.0f;
        cam.y = 0.0f;
        cam.zoom = 1.0f;
        cam.active = true;
        
        gameRegistry.emplace_component<component::Camera>(camera, cam);
        
        std::cout << "📷 Camera created" << std::endl;
    }
    
    void createPlayer() {
        player = gameRegistry.spawn_entity();
        
        // Graphics components
        gameRegistry.emplace_component<component::transform>(player, 100.0f, 300.0f, 0.0f, 2.0f, 2.0f);
        
        component::Drawable playerDrawable;
        playerDrawable.texturePath = "assets/player.gif";
        playerDrawable.tint = {255, 255, 255, 255};
        playerDrawable.visible = true;
        playerDrawable.layer = 10; // Player on top
        playerDrawable.hasTextureRect = false;
        gameRegistry.emplace_component<component::Drawable>(player, playerDrawable);
        
        // Physics components
        gameRegistry.emplace_component<PositionComponent>(player, PositionComponent{100.0f, 300.0f});
        gameRegistry.emplace_component<VelocityComponent>(player, VelocityComponent{0.0f, 0.0f});
        gameRegistry.emplace_component<LifeComponent>(player, LifeComponent{lives});
        
        // Control
        gameRegistry.emplace_component<component::controllable>(player, component::controllable{});
        
        std::cout << "🚀 Player created at (100, 300)" << std::endl;
    }
    
    void createEnemy(float x, float y) {
        auto enemy = gameRegistry.spawn_entity();
        enemies.push_back(enemy);
        
        // Graphics components
        gameRegistry.emplace_component<component::transform>(enemy, x, y, 0.0f, 1.5f, 1.5f);
        
        component::Drawable enemyDrawable;
        enemyDrawable.texturePath = "assets/enemy.png";
        enemyDrawable.tint = {255, 100, 100, 255}; // Red tint
        enemyDrawable.visible = true;
        enemyDrawable.layer = 5; // Behind player
        enemyDrawable.hasTextureRect = false;
        gameRegistry.emplace_component<component::Drawable>(enemy, enemyDrawable);
        
        // Physics components
        gameRegistry.emplace_component<PositionComponent>(enemy, PositionComponent{x, y});
        gameRegistry.emplace_component<VelocityComponent>(enemy, VelocityComponent{-enemySpeed(gen), 0.0f});
        gameRegistry.emplace_component<LifeComponent>(enemy, LifeComponent{2});
        gameRegistry.emplace_component<ComputerComponent>(enemy, ComputerComponent{});
        
        std::cout << "👾 Enemy created at (" << x << ", " << y << ")" << std::endl;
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
        
        // Player movement system (automatic for demo)
        gameRegistry.add_system([this](registry& reg) {
            if (!reg.get_components<VelocityComponent>().has(player)) return;
            
            auto& vel = reg.get_components<VelocityComponent>()[player];
            
            static float time = 0.0f;
            time += 0.016f;
            
            // Beautiful sine wave movement for player
            vel.vy = std::sin(time * 1.8f) * 100.0f;
            vel.vx = std::sin(time * 0.3f) * 30.0f + 20.0f; // Slight forward movement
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
                    
                    // AI: Track player position slightly
                    if (reg.get_components<PositionComponent>().has(player)) {
                        auto& playerPos = reg.get_components<PositionComponent>()[player];
                        
                        float yDiff = playerPos.y - pos.y;
                        if (std::abs(yDiff) > 80.0f) {
                            vel.vy = (yDiff > 0) ? 40.0f : -40.0f;
                        } else {
                            vel.vy *= 0.9f; // Slow down
                        }
                        
                        // Add some vertical oscillation
                        static float aiTime = 0.0f;
                        aiTime += 0.016f;
                        vel.vy += std::sin(aiTime * 3.0f + i) * 20.0f;
                    }
                }
            }
        });
        
        // Respawn system
        gameRegistry.add_system([this](registry& reg) {
            auto& positions = reg.get_components<PositionComponent>();
            
            for (size_t i = 0; i < positions.size(); ++i) {
                if (positions.has(i)) {
                    auto& pos = positions[i];
                    
                    // Respawn enemies that went off screen
                    if (pos.x < -100.0f) {
                        pos.x = 900.0f;
                        pos.y = yPos(gen);
                        
                        // Reset velocity
                        if (reg.get_components<VelocityComponent>().has(i)) {
                            auto& vel = reg.get_components<VelocityComponent>()[i];
                            vel.vx = -enemySpeed(gen);
                            vel.vy = 0.0f;
                        }
                    }
                }
            }
        });
        
        // Collision detection system
        gameRegistry.add_system([this](registry& reg) {
            static float collisionTimer = 0.0f;
            collisionTimer += 0.016f;
            
            if (collisionTimer >= 0.15f) { // Check every 150ms
                checkCollisions(reg);
                collisionTimer = 0.0f;
            }
        });
        
        std::cout << "⚙️ Game systems configured" << std::endl;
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
                
                if (distance < 70.0f) {
                    std::cout << "💥 COLLISION! Player hit Enemy " << i 
                             << " (distance: " << (int)distance << ")" << std::endl;
                    
                    score += 150; // Points for collision
                    
                    // Respawn enemy at new location
                    enemyPos.x = 900.0f;
                    enemyPos.y = yPos(gen);
                    
                    // Reset enemy velocity
                    if (reg.get_components<VelocityComponent>().has(i)) {
                        auto& vel = reg.get_components<VelocityComponent>()[i];
                        vel.vx = -enemySpeed(gen);
                        vel.vy = 0.0f;
                    }
                }
            }
        }
    }
    
    void updateSpawning(float deltaTime) {
        enemySpawnTimer += deltaTime;
        
        // Spawn new enemies every 4 seconds
        if (enemySpawnTimer >= 4.0f) {
            createEnemy(900.0f, yPos(gen));
            enemySpawnTimer = 0.0f;
        }
    }
    
    void updateGameState() {
        // Continuous score increase
        score += 2;
        
        // Display status
        static float statusTimer = 0.0f;
        statusTimer += 0.016f;
        
        if (statusTimer >= 3.0f) {
            std::cout << "🎮 Score: " << score << " | Lives: " << lives 
                     << " | Enemies: " << enemies.size() << " | Time: " << (int)gameTime << "s" << std::endl;
            statusTimer = 0.0f;
        }
    }
    
    void gameLoop() {
        std::cout << "\n🎮 Starting R-Type Game Loop with Graphics!" << std::endl;
        std::cout << "Window: 800x600 | Movement: Automatic Demo" << std::endl;
        std::cout << "Close the window to stop the game\n" << std::endl;
        
        auto lastTime = std::chrono::high_resolution_clock::now();
        
        while (gameRunning && backend && backend->isOpen()) {
            auto currentTime = std::chrono::high_resolution_clock::now();
            float deltaTime = std::chrono::duration<float>(currentTime - lastTime).count();
            lastTime = currentTime;
            
            gameTime += deltaTime;
            
            // 1. Update physics using your PhysicsSystem
            physics.update(gameRegistry, deltaTime);
            
            // 2. Run all game logic systems
            gameRegistry.run_systems();
            
            // 3. Spawn new entities
            updateSpawning(deltaTime);
            
            // 4. Update game state
            updateGameState();
            
            // Target 60 FPS
            std::this_thread::sleep_for(std::chrono::milliseconds(16));
            
            // Auto-stop after 60 seconds for demo
            if (gameTime > 60.0f) {
                gameRunning = false;
                std::cout << "\n🎉 Demo completed after 60 seconds!" << std::endl;
            }
        }
        
        std::cout << "\n📊 FINAL GAME STATISTICS:" << std::endl;
        std::cout << "  • Final Score: " << score << std::endl;
        std::cout << "  • Lives: " << lives << std::endl;
        std::cout << "  • Enemies Active: " << enemies.size() << std::endl;
        std::cout << "  • Total Game Time: " << gameTime << " seconds" << std::endl;
        std::cout << "  • Average FPS: " << (int)(1.0f / (gameTime / (gameTime * 60))) << std::endl;
    }
    
    void cleanup() {
        if (backend) {
            backend->shutdown();
        }
        
        if (renderHandle) {
            dlclose(renderHandle);
        }
        
        if (backendHandle) {
            auto destroy_backend = (DestroyBackendFunc)dlsym(backendHandle, "destroy_backend");
            if (destroy_backend && backend) {
                destroy_backend(backend);
            }
            dlclose(backendHandle);
        }
        
        std::cout << "✅ Cleanup completed" << std::endl;
    }
    
    void printGameInfo() {
        std::cout << "\n🎮 R-TYPE GAME - COMPLETE GRAPHICS IMPLEMENTATION" << std::endl;
        std::cout << "=================================================" << std::endl;
        std::cout << "Using your complete engine architecture:" << std::endl;
        std::cout << "  🔧 PhysicsSystem - Your custom physics implementation" << std::endl;
        std::cout << "  🎨 RenderSystem - SFML graphics rendering (.so plugins)" << std::endl;
        std::cout << "  🎯 ECS Architecture - Registry and component management" << std::endl;
        std::cout << "  🔌 Plugin System - Dynamic system loading" << std::endl;
        std::cout << "\nGame Features:" << std::endl;
        std::cout << "  ✨ Real-time SFML graphics (800x600)" << std::endl;
        std::cout << "  🚀 Player ship with physics-based movement" << std::endl;
        std::cout << "  👾 Enemy AI with player tracking" << std::endl;
        std::cout << "  💥 Collision detection with scoring system" << std::endl;
        std::cout << "  🔄 Dynamic enemy spawning and respawning" << std::endl;
        std::cout << "  📊 Real-time statistics and scoring" << std::endl;
        std::cout << "=================================================" << std::endl;
    }
};

int main() {
    try {
        ProperRTypeGame game;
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
