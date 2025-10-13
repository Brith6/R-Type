#include "GameEngine/Registry/SparseArrayImpl.hpp"
#include "GameEngine/Registry/RegistryImpl.hpp"

#include <iostream>
#include <chrono>
#include <thread>
#include <cmath>

class MinimalRTypeDemo {
private:
    registry gameRegistry;
    
    // Game entities
    registry::entity_t player;
    std::vector<registry::entity_t> entities;
    
    // Simple position tracking (without components)
    struct EntityData {
        float x, y;
        float vx, vy;
        std::string type;
    };
    std::vector<EntityData> entityPositions;
    
    // Game state
    int frameCount = 0;
    bool gameRunning = true;
    float gameTime = 0.0f;
    
public:
    MinimalRTypeDemo() {
        initializeDemo();
    }
    
    void initializeDemo() {
        std::cout << "🚀 Initializing Minimal R-Type Demo..." << std::endl;
        
        // Create player entity (just using registry for entity management)
        player = gameRegistry.spawn_entity();
        entities.push_back(player);
        entityPositions.push_back({100.0f, 300.0f, 0.0f, 0.0f, "Player"});
        
        // Create some enemies
        for (int i = 0; i < 3; ++i) {
            auto enemy = gameRegistry.spawn_entity();
            entities.push_back(enemy);
            entityPositions.push_back({
                400.0f + i * 150.0f, 
                200.0f + i * 50.0f, 
                -50.0f, 0.0f, 
                "Enemy"
            });
        }
        
        setupMinimalSystems();
        
        std::cout << "✅ Minimal R-Type Demo initialized!" << std::endl;
        std::cout << "  • Player: Entity " << player << std::endl;
        std::cout << "  • Total entities: " << entities.size() << std::endl;
    }
    
    void setupMinimalSystems() {
        // Simple movement and game logic system
        gameRegistry.add_system([this](registry& reg) {
            (void)reg; // Avoid unused parameter warning
            
            // Update all entity positions
            for (size_t i = 0; i < entityPositions.size(); ++i) {
                auto& data = entityPositions[i];
                
                if (data.type == "Player") {
                    // Player sine wave movement
                    static float time = 0.0f;
                    time += 0.016f;
                    data.y = 300.0f + std::sin(time * 2.0f) * 80.0f;
                    data.x = 100.0f + std::sin(time * 0.5f) * 20.0f; // Slight horizontal drift
                } else {
                    // Enemies move left
                    data.x += data.vx * 0.016f; // 60 FPS
                    
                    // Simple vertical oscillation
                    static float enemyTime = 0.0f;
                    enemyTime += 0.016f;
                    data.y += std::sin(enemyTime * 3.0f + i) * 20.0f * 0.016f;
                    
                    // Respawn enemies when they go off screen
                    if (data.x < -50.0f) {
                        data.x = 850.0f;
                        data.y = 150.0f + (i * 80) % 400;
                        data.vx = -30.0f - (i * 10.0f); // Varying speeds
                    }
                }
                
                // Keep entities in bounds
                if (data.y < 50.0f) data.y = 50.0f;
                if (data.y > 550.0f) data.y = 550.0f;
            }
        });
        
        // Display/logging system
        gameRegistry.add_system([this](registry& reg) {
            (void)reg; // Avoid unused parameter warning
            
            static int displayFrame = 0;
            displayFrame++;
            
            // Display positions every 120 frames (about 2 seconds at 60fps)
            if (displayFrame % 120 == 0) {
                std::cout << "🎬 Frame " << frameCount << " - R-Type Game State:" << std::endl;
                
                for (size_t i = 0; i < entityPositions.size(); ++i) {
                    const auto& data = entityPositions[i];
                    std::cout << "  " << data.type << " " << entities[i] 
                             << ": (" << (int)data.x << ", " << (int)data.y << ")"
                             << " Speed: " << (int)data.vx << std::endl;
                }
                
                // Simple collision detection demo
                float playerX = entityPositions[0].x;
                float playerY = entityPositions[0].y;
                
                for (size_t i = 1; i < entityPositions.size(); ++i) {
                    const auto& enemy = entityPositions[i];
                    float distance = std::sqrt(
                        (playerX - enemy.x) * (playerX - enemy.x) +
                        (playerY - enemy.y) * (playerY - enemy.y)
                    );
                    
                    if (distance < 50.0f) {
                        std::cout << "  💥 COLLISION DETECTED! Player near Enemy " 
                                 << entities[i] << " (distance: " << (int)distance << ")" << std::endl;
                    }
                }
            }
        });
        
        std::cout << "✅ Minimal systems configured" << std::endl;
    }
    
    void gameLoop() {
        std::cout << "\n🎮 Starting Minimal R-Type Demo Loop..." << std::endl;
        std::cout << "This demonstrates ECS without graphics components!" << std::endl;
        std::cout << "Press Ctrl+C to stop\n" << std::endl;
        
        auto lastTime = std::chrono::high_resolution_clock::now();
        
        while (gameRunning) {
            auto currentTime = std::chrono::high_resolution_clock::now();
            float deltaTime = std::chrono::duration<float>(currentTime - lastTime).count();
            lastTime = currentTime;
            
            gameTime += deltaTime;
            frameCount++;
            
            // Run ECS systems
            gameRegistry.run_systems();
            
            // Target 60 FPS
            std::this_thread::sleep_for(std::chrono::milliseconds(16));
            
            // Stop after 20 seconds for demo
            if (gameTime > 20.0f) {
                gameRunning = false;
                std::cout << "\n🎉 Demo completed after 20 seconds!" << std::endl;
            }
        }
        
        // Final state
        std::cout << "\n📊 FINAL GAME STATE:" << std::endl;
        for (size_t i = 0; i < entityPositions.size(); ++i) {
            const auto& data = entityPositions[i];
            std::cout << "  " << data.type << " " << entities[i] 
                     << ": Final position (" << (int)data.x << ", " << (int)data.y << ")" << std::endl;
        }
        
        std::cout << "\n📊 DEMO STATISTICS:" << std::endl;
        std::cout << "  • Total Frames: " << frameCount << std::endl;
        std::cout << "  • Entities Managed: " << entities.size() << std::endl;
        std::cout << "  • Average FPS: " << (int)(frameCount / gameTime) << std::endl;
        std::cout << "  • Demo Time: " << gameTime << " seconds" << std::endl;
    }
    
    void printDemoInfo() {
        std::cout << "\n🎮 MINIMAL R-TYPE ECS DEMONSTRATION" << std::endl;
        std::cout << "===================================" << std::endl;
        std::cout << "Using your ECS architecture:" << std::endl;
        std::cout << "  • Registry system for entity management" << std::endl;
        std::cout << "  • System execution framework" << std::endl;
        std::cout << "  • Entity lifecycle management" << std::endl;
        std::cout << "\nDemo Features:" << std::endl;
        std::cout << "  • Player entity with dynamic movement" << std::endl;
        std::cout << "  • Multiple enemy entities" << std::endl;
        std::cout << "  • Collision detection logic" << std::endl;
        std::cout << "  • Real-time position tracking" << std::endl;
        std::cout << "  • Automatic entity respawning" << std::endl;
        std::cout << "===================================" << std::endl;
    }
};

int main() {
    try {
        MinimalRTypeDemo demo;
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
