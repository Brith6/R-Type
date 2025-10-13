#include "GameEngine/Registry/SparseArrayImpl.hpp"
#include "GameEngine/Registry/RegistryImpl.hpp"

// Only use basic components that are guaranteed to work
#include "GameEngine/Graphic/Components/hpp/Transform.hpp"
#include "GameEngine/Graphic/Components/hpp/Drawable.hpp"

// Systems
#include "GameEngine/Physics/Systems/PhysicsSystem.hpp"

#include <iostream>
#include <chrono>
#include <thread>
#include <random>
#include <cmath>

class BasicRTypeDemo {
private:
    registry gameRegistry;
    
    // Game entities
    registry::entity_t player;
    std::vector<registry::entity_t> entities;
    
    // Game state
    int frameCount = 0;
    bool gameRunning = true;
    float gameTime = 0.0f;
    
public:
    BasicRTypeDemo() {
        initializeDemo();
    }
    
    void initializeDemo() {
        std::cout << "🚀 Initializing Basic R-Type Demo..." << std::endl;
        
        // Create player entity
        player = gameRegistry.spawn_entity();
        entities.push_back(player);
        
        // Add transform component
        gameRegistry.emplace_component<component::transform>(player, 
            component::transform{100.0f, 300.0f, 0.0f, 1.0f, 1.0f});
        
        // Add drawable component
        component::Drawable playerDrawable;
        playerDrawable.texturePath = "assets/player.gif";
        playerDrawable.tint = {255, 255, 255, 255};
        playerDrawable.visible = true;
        playerDrawable.layer = 2;
        playerDrawable.hasTextureRect = false;
        gameRegistry.emplace_component<component::Drawable>(player, playerDrawable);
        
        // Create some enemies
        for (int i = 0; i < 3; ++i) {
            createBasicEnemy(400.0f + i * 150.0f, 200.0f + i * 50.0f);
        }
        
        setupBasicSystems();
        
        std::cout << "✅ Basic R-Type Demo initialized!" << std::endl;
        std::cout << "  • Player: Entity " << player << std::endl;
        std::cout << "  • Total entities: " << entities.size() << std::endl;
    }
    
    void createBasicEnemy(float x, float y) {
        auto enemy = gameRegistry.spawn_entity();
        entities.push_back(enemy);
        
        // Transform
        gameRegistry.emplace_component<component::transform>(enemy, 
            component::transform{x, y, 0.0f, 1.0f, 1.0f});
        
        // Drawable
        component::Drawable enemyDrawable;
        enemyDrawable.texturePath = "assets/enemy.png";
        enemyDrawable.tint = {255, 100, 100, 255}; // Red tint for enemies
        enemyDrawable.visible = true;
        enemyDrawable.layer = 1;
        enemyDrawable.hasTextureRect = false;
        gameRegistry.emplace_component<component::Drawable>(enemy, enemyDrawable);
        
        std::cout << "✅ Enemy created at (" << x << ", " << y << ") - Entity " << enemy << std::endl;
    }
    
    void setupBasicSystems() {
        // Simple movement system
        gameRegistry.add_system([this](registry& reg) {
            auto& transforms = reg.get_components<component::transform>();
            
            for (size_t i = 0; i < transforms.size(); ++i) {
                if (transforms.has(i)) {
                    auto& transform = transforms[i];
                    
                    if (i == player) {
                        // Player sine wave movement
                        static float time = 0.0f;
                        time += 0.016f;
                        transform._y = 300.0f + std::sin(time * 2.0f) * 50.0f;
                        transform._x = 100.0f; // Stay at left side
                    } else {
                        // Enemies move left
                        transform._x -= 1.0f;
                        
                        // Simple vertical oscillation
                        static float enemyTime = 0.0f;
                        enemyTime += 0.01f;
                        transform._y += std::sin(enemyTime + i) * 0.5f;
                        
                        // Respawn enemies when they go off screen
                        if (transform._x < -50.0f) {
                            transform._x = 850.0f;
                            transform._y = 100.0f + ((int)(i * 100) % 500);
                        }
                    }
                }
            }
        });
        
        // Rendering/display system
        gameRegistry.add_system([this](registry& reg) {
            auto& transforms = reg.get_components<component::transform>();
            auto& drawables = reg.get_components<component::Drawable>();
            
            static int displayFrame = 0;
            displayFrame++;
            
            // Display positions every 60 frames (about 1 second at 60fps)
            if (displayFrame % 60 == 0) {
                std::cout << "🎬 Frame " << frameCount << " - Entity positions:" << std::endl;
                
                size_t maxSize = std::min(transforms.size(), drawables.size());
                
                for (size_t i = 0; i < maxSize; ++i) {
                    if (transforms.has(i) && drawables.has(i)) {
                        auto& transform = transforms[i];
                        auto& drawable = drawables[i];
                        
                        std::string type = (i == player) ? "Player" : "Enemy";
                        std::cout << "  " << type << " " << i << ": (" 
                                 << (int)transform._x << ", " << (int)transform._y 
                                 << ") Layer:" << drawable.layer << std::endl;
                    }
                }
            }
        });
        
        std::cout << "✅ Basic systems configured" << std::endl;
    }
    
    void gameLoop() {
        std::cout << "\n🎮 Starting Basic R-Type Demo Loop..." << std::endl;
        std::cout << "Watch the entities move in the console output!" << std::endl;
        std::cout << "Press Ctrl+C to stop\n" << std::endl;
        
        auto lastTime = std::chrono::high_resolution_clock::now();
        
        while (gameRunning) {
            auto currentTime = std::chrono::high_resolution_clock::now();
            float deltaTime = std::chrono::duration<float>(currentTime - lastTime).count();
            lastTime = currentTime;
            
            gameTime += deltaTime;
            frameCount++;
            
            // Run game systems
            gameRegistry.run_systems();
            
            // Target 60 FPS
            std::this_thread::sleep_for(std::chrono::milliseconds(16));
            
            // Stop after 15 seconds for demo
            if (gameTime > 15.0f) {
                gameRunning = false;
                std::cout << "\n🎉 Demo completed after 15 seconds!" << std::endl;
            }
        }
        
        std::cout << "\n📊 DEMO STATISTICS:" << std::endl;
        std::cout << "  • Total Frames: " << frameCount << std::endl;
        std::cout << "  • Entities Managed: " << entities.size() << std::endl;
        std::cout << "  • Average FPS: " << frameCount / gameTime << std::endl;
        std::cout << "  • Demo Time: " << gameTime << " seconds" << std::endl;
    }
    
    void printDemoInfo() {
        std::cout << "\n🎮 BASIC R-TYPE ECS DEMONSTRATION" << std::endl;
        std::cout << "=================================" << std::endl;
        std::cout << "Using your ECS architecture:" << std::endl;
        std::cout << "  • Registry system for entity management" << std::endl;
        std::cout << "  • Component system (Transform, Drawable)" << std::endl;
        std::cout << "  • System execution for game logic" << std::endl;
        std::cout << "\nDemo Features:" << std::endl;
        std::cout << "  • Player entity with sine-wave movement" << std::endl;
        std::cout << "  • Enemy entities moving across screen" << std::endl;
        std::cout << "  • Real-time position updates" << std::endl;
        std::cout << "  • Automatic entity respawning" << std::endl;
        std::cout << "=================================" << std::endl;
    }
};

int main() {
    try {
        BasicRTypeDemo demo;
        demo.printDemoInfo();
        demo.gameLoop();
        
        return 0;
        
    } catch (const std::exception& e) {
        std::cerr << "❌ Demo Error: " << e.what() << std::endl;
        return 1;
    } catch (...) {
        std::cerr << "❌ Unknown demo error" << std::endl;
        return 1;
    }
}
