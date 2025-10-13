// R-Type avec système graphique SFML - Version simplifiée et robuste
#include "GameEngine/Registry/SparseArrayImpl.hpp"
#include "GameEngine/Registry/RegistryImpl.hpp"
#include "GameEngine/Registry/SystemLoader.hpp"

#include "GameEngine/Graphic/Components/hpp/Transform.hpp"
#include "GameEngine/Graphic/Components/hpp/Drawable.hpp"
#include "GameEngine/Graphic/Components/hpp/Controllable.hpp"

#include "GameEngine/Physics/Components/Physics.hpp"
#include "GameEngine/Physics/Components/Movement.hpp"
#include "GameEngine/Physics/Systems/PhysicsSystem.hpp"

#include "GameEngine/Graphic/back_lib/IGraphicsBackend.hpp"

// Simple components for the game
struct LifeComponent {
    int health = 1;
};

struct ComputerComponent {
    // Marker component for AI entities
};

#include <dlfcn.h>
#include <iostream>
#include <chrono>
#include <thread>
#include <random>
#include <cmath>
#include <memory>

typedef graphics::IGraphicsBackend* (*CreateBackendFunc)();
typedef void (*DestroyBackendFunc)(graphics::IGraphicsBackend*);
typedef void (*SetBackendFunc)(graphics::IGraphicsBackend*);

class SimpleRTypeWithGraphics {
private:
    registry gameRegistry;
    PhysicsSystem physics;
    
    // Graphics
    void* backendHandle = nullptr;
    void* renderHandle = nullptr;
    graphics::IGraphicsBackend* backend = nullptr;
    
    // Game entities
    registry::entity_t player;
    std::vector<registry::entity_t> enemies;
    
    // Game state
    int score = 0;
    float gameTime = 0.0f;
    std::random_device rd;
    std::mt19937 gen;
    std::uniform_real_distribution<float> yPos{50.0f, 450.0f};
    
public:
    SimpleRTypeWithGraphics() : gen(rd()) {}
    
    ~SimpleRTypeWithGraphics() {
        cleanup();
    }
    
    bool initializeGraphics() {
        std::cout << "🎨 Initializing Graphics System..." << std::endl;
        
        // Load SFML backend
        backendHandle = dlopen("./LibEngine/Backends/sfml_backend.so", RTLD_NOW | RTLD_GLOBAL);
        if (!backendHandle) {
            std::cerr << "❌ Failed to load SFML backend: " << dlerror() << std::endl;
            return false;
        }
        
        auto create_backend = (CreateBackendFunc)dlsym(backendHandle, "create_backend");
        if (!create_backend) {
            std::cerr << "❌ Failed to find create_backend function" << std::endl;
            return false;
        }
        
        backend = create_backend();
        if (!backend) {
            std::cerr << "❌ Failed to create backend instance" << std::endl;
            return false;
        }
        
        std::cout << "✅ SFML Backend loaded" << std::endl;
        
        // Initialize window
        try {
            backend->init(800, 600, "R-Type with Graphics");
            std::cout << "✅ Window created: 800x600" << std::endl;
            std::cout << "✅ Window status: " << (backend->isOpen() ? "OPEN" : "CLOSED") << std::endl;
        } catch (...) {
            std::cerr << "❌ Failed to initialize window" << std::endl;
            return false;
        }
        
        // Load render system
        renderHandle = dlopen("./LibEngine/Systems/render_system.so", RTLD_NOW);
        if (!renderHandle) {
            std::cerr << "❌ Failed to load render system: " << dlerror() << std::endl;
            return false;
        }
        
        // Set backend for render system
        auto set_backend = (SetBackendFunc)dlsym(renderHandle, "set_graphics_backend");
        if (set_backend) {
            set_backend(backend);
            std::cout << "✅ Graphics backend set for render system" << std::endl;
        }
        
        // Register render system
        auto register_render = (void(*)(registry&))dlsym(renderHandle, "register_systems");
        if (register_render) {
            register_render(gameRegistry);
            std::cout << "✅ Render system registered" << std::endl;
        }
        
        return backend && backend->isOpen();
    }
    
    void initializeGame() {
        std::cout << "🎮 Initializing Game Logic..." << std::endl;
        
        // Register components
        gameRegistry.register_components<component::transform>();
        gameRegistry.register_components<component::Drawable>();
        gameRegistry.register_components<PositionComponent>();
        gameRegistry.register_components<VelocityComponent>();
        gameRegistry.register_components<LifeComponent>();
        gameRegistry.register_components<ComputerComponent>();
        
        std::cout << "✅ Components registered" << std::endl;
        
        createPlayer();
        createEnemies();
        setupGameSystems();
        
        std::cout << "✅ Game initialized" << std::endl;
    }
    
    void createPlayer() {
        player = gameRegistry.spawn_entity();
        
        // Graphics components
        gameRegistry.emplace_component<component::transform>(player, 100.0f, 300.0f, 0.0f, 2.0f, 2.0f);
        
        component::Drawable playerDrawable;
        playerDrawable.texturePath = "assets/player.gif";
        playerDrawable.tint = {0, 255, 0, 255}; // Green tint
        playerDrawable.visible = true;
        playerDrawable.layer = 10;
        playerDrawable.hasTextureRect = false;
        gameRegistry.emplace_component<component::Drawable>(player, playerDrawable);
        
        // Physics components
        gameRegistry.emplace_component<PositionComponent>(player, PositionComponent{100.0f, 300.0f});
        gameRegistry.emplace_component<VelocityComponent>(player, VelocityComponent{0.0f, 0.0f});
        gameRegistry.emplace_component<LifeComponent>(player, LifeComponent{3});
        
        std::cout << "🚀 Player created with graphics" << std::endl;
    }
    
    void createEnemies() {
        for (int i = 0; i < 3; ++i) {
            auto enemy = gameRegistry.spawn_entity();
            enemies.push_back(enemy);
            
            float x = 600.0f + i * 150.0f;
            float y = yPos(gen);
            
            // Graphics components
            gameRegistry.emplace_component<component::transform>(enemy, x, y, 0.0f, 1.5f, 1.5f);
            
            component::Drawable enemyDrawable;
            enemyDrawable.texturePath = "assets/player.gif"; // Use same texture for simplicity
            enemyDrawable.tint = {255, 100, 100, 255}; // Red tint for enemies
            enemyDrawable.visible = true;
            enemyDrawable.layer = 5;
            enemyDrawable.hasTextureRect = false;
            gameRegistry.emplace_component<component::Drawable>(enemy, enemyDrawable);
            
            // Physics components
            gameRegistry.emplace_component<PositionComponent>(enemy, PositionComponent{x, y});
            gameRegistry.emplace_component<VelocityComponent>(enemy, VelocityComponent{-100.0f, 0.0f});
            gameRegistry.emplace_component<ComputerComponent>(enemy, ComputerComponent{});
            
            std::cout << "👾 Enemy " << i << " created at (" << x << ", " << y << ")" << std::endl;
        }
    }
    
    void setupGameSystems() {
        // Synchronization system: Position -> Transform
        gameRegistry.add_system([this](registry& reg) {
            auto& positions = reg.get_components<PositionComponent>();
            auto& transforms = reg.get_components<component::transform>();
            
            for (size_t i = 0; i < std::min(positions.size(), transforms.size()); ++i) {
                if (positions.has(i) && transforms.has(i)) {
                    auto& pos = positions[i];
                    auto& transform = transforms[i];
                    transform._x = pos.x;
                    transform._y = pos.y;
                }
            }
        });
        
        // Player movement system
        gameRegistry.add_system([this](registry& reg) {
            auto& velocities = reg.get_components<VelocityComponent>();
            
            if (velocities.has(player)) {
                auto& vel = velocities[player];
                
                // Sinusoidal movement
                vel.vy = std::sin(gameTime * 2.0f) * 80.0f;
                vel.vx = 20.0f; // Forward movement
            }
        });
        
        // Enemy AI system
        gameRegistry.add_system([this](registry& reg) {
            auto& positions = reg.get_components<PositionComponent>();
            auto& velocities = reg.get_components<VelocityComponent>();
            auto& computers = reg.get_components<ComputerComponent>();
            
            for (size_t i = 0; i < positions.size(); ++i) {
                if (positions.has(i) && velocities.has(i) && computers.has(i)) {
                    auto& pos = positions[i];
                    auto& vel = velocities[i];
                    
                    // Simple AI: vertical sine wave
                    vel.vy = std::sin(gameTime + i * 1.5f) * 60.0f;
                    
                    // Respawn if off-screen
                    if (pos.x < -50.0f) {
                        pos.x = 850.0f;
                        pos.y = yPos(gen);
                        score += 10;
                    }
                }
            }
        });
        
        // Collision system
        gameRegistry.add_system([this](registry& reg) {
            auto& positions = reg.get_components<PositionComponent>();
            auto& computers = reg.get_components<ComputerComponent>();
            
            if (!positions.has(player)) return;
            
            auto& playerPos = positions[player];
            
            for (size_t i = 0; i < positions.size(); ++i) {
                if (positions.has(i) && computers.has(i)) {
                    auto& enemyPos = positions[i];
                    
                    float dx = playerPos.x - enemyPos.x;
                    float dy = playerPos.y - enemyPos.y;
                    float distance = std::sqrt(dx*dx + dy*dy);
                    
                    if (distance < 40.0f) {
                        // Collision! Respawn enemy
                        enemyPos.x = 850.0f;
                        enemyPos.y = yPos(gen);
                        score += 100;
                    }
                }
            }
        });
        
        std::cout << "⚙️ Game systems configured" << std::endl;
    }
    
    void gameLoop() {
        if (!backend || !backend->isOpen()) {
            std::cerr << "❌ Cannot start game - no valid window" << std::endl;
            return;
        }
        
        std::cout << "\n🎮 Starting Graphics Game Loop (20 seconds)" << std::endl;
        
        auto startTime = std::chrono::high_resolution_clock::now();
        auto lastTime = startTime;
        int frameCount = 0;
        
        while (gameTime < 20.0f && backend && backend->isOpen()) {
            try {
                auto currentTime = std::chrono::high_resolution_clock::now();
                float deltaTime = std::chrono::duration<float>(currentTime - lastTime).count();
                lastTime = currentTime;
                gameTime = std::chrono::duration<float>(currentTime - startTime).count();
                
                // Clear window (black background)
                backend->clear(0, 0, 0);
                
                // Update physics
                physics.update(gameRegistry, deltaTime);
                
                // Run game systems
                gameRegistry.run_systems();
                
                // Display window
                backend->display();
                
                score += 2;
                frameCount++;
                
                // Show progress every 5 seconds
                if (frameCount % 300 == 0) {
                    std::cout << "🎮 Graphics Game - Time: " << (int)gameTime << "s | Score: " << score 
                             << " | FPS: " << (int)(frameCount / gameTime) << std::endl;
                }
                
                // 60 FPS target
                std::this_thread::sleep_for(std::chrono::milliseconds(16));
                
            } catch (const std::exception& e) {
                std::cerr << "⚠️ Frame error: " << e.what() << std::endl;
                continue;
            } catch (...) {
                std::cerr << "⚠️ Unknown frame error" << std::endl;
                continue;
            }
        }
        
        std::cout << "\n🎉 GRAPHICS GAME COMPLETED!" << std::endl;
        std::cout << "📊 Final Score: " << score << std::endl;
        std::cout << "📊 Total Frames: " << frameCount << std::endl;
        std::cout << "📊 Average FPS: " << (int)(frameCount / gameTime) << std::endl;
    }
    
    void cleanup() {
        try {
            if (backend) {
                backend->shutdown();
            }
            
            if (renderHandle) {
                dlclose(renderHandle);
                renderHandle = nullptr;
            }
            
            if (backendHandle) {
                auto destroy_backend = (DestroyBackendFunc)dlsym(backendHandle, "destroy_backend");
                if (destroy_backend && backend) {
                    destroy_backend(backend);
                }
                dlclose(backendHandle);
                backendHandle = nullptr;
            }
            
            backend = nullptr;
            std::cout << "✅ Graphics cleanup completed" << std::endl;
        } catch (...) {
            std::cout << "⚠️ Cleanup completed with minor issues" << std::endl;
        }
    }
    
    bool run() {
        std::cout << "\n🎨 R-TYPE WITH GRAPHICS SYSTEM" << std::endl;
        std::cout << "===============================" << std::endl;
        
        if (!initializeGraphics()) {
            std::cerr << "❌ Graphics initialization failed" << std::endl;
            return false;
        }
        
        initializeGame();
        gameLoop();
        
        return true;
    }
};

int main() {
    SimpleRTypeWithGraphics game;
    
    if (!game.run()) {
        std::cerr << "❌ Game failed to run" << std::endl;
        return 1;
    }
    
    return 0;
}
