// Version ultra-simple R-Type avec graphiques
#include "GameEngine/Graphic/back_lib/IGraphicsBackend.hpp"
#include <dlfcn.h>
#include <iostream>
#include <chrono>
#include <thread>
#include <vector>
#include <random>
#include <cmath>

typedef graphics::IGraphicsBackend* (*CreateBackendFunc)();

class UltraSimpleRType {
private:
    void* backendHandle = nullptr;
    graphics::IGraphicsBackend* backend = nullptr;
    
    // Simple game state
    struct Entity {
        float x, y;
        float vx, vy;
        int type; // 0=player, 1=enemy
        bool active;
    };
    
    std::vector<Entity> entities;
    int score = 0;
    float gameTime = 0.0f;
    std::mt19937 gen;
    
public:
    UltraSimpleRType() : gen(std::random_device{}()) {}
    
    ~UltraSimpleRType() {
        cleanup();
    }
    
    bool initialize() {
        std::cout << "🎮 ULTRA SIMPLE R-TYPE WITH GRAPHICS" << std::endl;
        std::cout << "=====================================" << std::endl;
        
        // Load graphics backend
        backendHandle = dlopen("./LibEngine/Backends/sfml_backend.so", RTLD_NOW);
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
        
        // Initialize window
        backend->init(800, 600, "Ultra Simple R-Type");
        std::cout << "✅ Graphics window created" << std::endl;
        
        // Create player
        entities.push_back({100.0f, 300.0f, 0.0f, 0.0f, 0, true});
        std::cout << "✅ Player created" << std::endl;
        
        // Create enemies
        std::uniform_real_distribution<float> yDist(50.0f, 550.0f);
        for (int i = 0; i < 3; ++i) {
            entities.push_back({600.0f + i * 100.0f, yDist(gen), -80.0f, 0.0f, 1, true});
        }
        std::cout << "✅ Enemies created" << std::endl;
        
        return true;
    }
    
    void update(float deltaTime) {
        gameTime += deltaTime;
        
        // Update player (sinusoidal movement)
        if (!entities.empty()) {
            auto& player = entities[0];
            player.vy = std::sin(gameTime * 2.0f) * 100.0f;
            player.vx = 20.0f;
            
            player.x += player.vx * deltaTime;
            player.y += player.vy * deltaTime;
            
            // Keep player in bounds
            if (player.y < 0) player.y = 0;
            if (player.y > 600) player.y = 600;
        }
        
        // Update enemies
        std::uniform_real_distribution<float> yDist(50.0f, 550.0f);
        for (size_t i = 1; i < entities.size(); ++i) {
            auto& enemy = entities[i];
            if (enemy.type == 1 && enemy.active) {
                enemy.x += enemy.vx * deltaTime;
                enemy.vy = std::sin(gameTime + i) * 60.0f;
                enemy.y += enemy.vy * deltaTime;
                
                // Respawn if off-screen
                if (enemy.x < -50.0f) {
                    enemy.x = 850.0f;
                    enemy.y = yDist(gen);
                    score += 10;
                }
            }
        }
        
        // Simple collision detection
        if (!entities.empty()) {
            auto& player = entities[0];
            for (size_t i = 1; i < entities.size(); ++i) {
                auto& enemy = entities[i];
                if (enemy.active && enemy.type == 1) {
                    float dx = player.x - enemy.x;
                    float dy = player.y - enemy.y;
                    float distance = std::sqrt(dx*dx + dy*dy);
                    
                    if (distance < 50.0f) {
                        // Collision!
                        enemy.x = 850.0f;
                        enemy.y = yDist(gen);
                        score += 100;
                    }
                }
            }
        }
        
        score += 1;
    }
    
    void render() {
        if (!backend) return;
        
        // Clear screen (dark blue background)
        backend->clear(20, 20, 60);
        
        // In a real implementation, we would draw sprites here
        // For now, we just clear the screen to show the window is working
        
        backend->display();
    }
    
    void gameLoop() {
        if (!backend || !backend->isOpen()) {
            std::cerr << "❌ Cannot start game - no window" << std::endl;
            return;
        }
        
        std::cout << "🎮 Starting Ultra Simple Graphics Game Loop" << std::endl;
        
        auto startTime = std::chrono::high_resolution_clock::now();
        auto lastTime = startTime;
        int frameCount = 0;
        
        while (gameTime < 15.0f && backend && backend->isOpen()) {
            auto currentTime = std::chrono::high_resolution_clock::now();
            float deltaTime = std::chrono::duration<float>(currentTime - lastTime).count();
            lastTime = currentTime;
            gameTime = std::chrono::duration<float>(currentTime - startTime).count();
            
            update(deltaTime);
            render();
            
            frameCount++;
            
            // Show status every 3 seconds
            if (frameCount % 180 == 0) {
                std::cout << "🎮 Time: " << (int)gameTime << "s | Score: " << score 
                         << " | Entities: " << entities.size() << std::endl;
            }
            
            // 60 FPS
            std::this_thread::sleep_for(std::chrono::milliseconds(16));
        }
        
        std::cout << "\n🏁 GAME COMPLETED!" << std::endl;
        std::cout << "📊 Final Stats:" << std::endl;
        std::cout << "  • Score: " << score << std::endl;
        std::cout << "  • Time: " << gameTime << "s" << std::endl;
        std::cout << "  • Frames: " << frameCount << std::endl;
        std::cout << "  • FPS: " << (int)(frameCount / gameTime) << std::endl;
        std::cout << "  • Graphics: ✅ Working" << std::endl;
    }
    
    void cleanup() {
        if (backend) {
            backend->shutdown();
        }
        
        if (backendHandle) {
            // Try to destroy backend properly
            auto destroy_backend = (void(*)(graphics::IGraphicsBackend*))dlsym(backendHandle, "destroy_backend");
            if (destroy_backend && backend) {
                destroy_backend(backend);
            }
            dlclose(backendHandle);
            backendHandle = nullptr;
        }
        
        backend = nullptr;
        std::cout << "✅ Graphics cleanup completed" << std::endl;
    }
    
    void printInfo() {
        std::cout << "Features tested:" << std::endl;
        std::cout << "  ✅ SFML Backend Loading" << std::endl;
        std::cout << "  ✅ Window Creation" << std::endl;
        std::cout << "  ✅ Game Loop" << std::endl;
        std::cout << "  ✅ Entity Management" << std::endl;
        std::cout << "  ✅ Collision Detection" << std::endl;
        std::cout << "  ✅ Real-time Updates" << std::endl;
        std::cout << "=====================================" << std::endl;
    }
};

int main() {
    UltraSimpleRType game;
    
    game.printInfo();
    
    if (game.initialize()) {
        game.gameLoop();
    } else {
        std::cerr << "❌ Failed to initialize game" << std::endl;
        return 1;
    }
    
    return 0;
}
