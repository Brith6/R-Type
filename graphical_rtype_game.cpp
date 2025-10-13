#include "GameEngine/Registry/SparseArrayImpl.hpp"
#include "GameEngine/Registry/RegistryImpl.hpp"

// Physics Components
#include "GameEngine/Physics/Components/Physics.hpp"
#include "GameEngine/Physics/Components/Movement.hpp"
#include "GameEngine/Physics/Components/Enemy.hpp"

// Graphics Components
#include "GameEngine/Graphic/Components/hpp/Transform.hpp"
#include "GameEngine/Graphic/Components/hpp/Drawable.hpp"
#include "GameEngine/Graphic/Components/hpp/Camera.hpp"
#include "GameEngine/Graphic/Components/hpp/Controllable.hpp"

// Graphics Backend
#include "GameEngine/Graphic/back_lib/IGraphicsBackend.hpp"
#include "GameEngine/Graphic/back_lib/SFMLBackend.hpp"

// Systems
#include "GameEngine/Physics/Systems/PhysicsSystem.hpp"
#include "GameEngine/Graphic/Systems/Render_system.hpp"
#include "GameEngine/Graphic/Systems/Input_system.hpp"

#include <iostream>
#include <chrono>
#include <thread>
#include <random>
#include <memory>

// External functions from render system
extern "C" void set_graphics_backend(graphics::IGraphicsBackend* backend);
extern "C" void register_systems(registry& reg);

class GraphicalRTypeGame {
private:
    registry gameRegistry;
    PhysicsSystem physics;
    std::unique_ptr<graphics::SFMLBackend> graphicsBackend;
    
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
    
    // Input state
    bool leftPressed = false;
    bool rightPressed = false;
    bool upPressed = false;
    bool downPressed = false;
    bool shootPressed = false;
    
    // Random number generator
    std::random_device rd;
    std::mt19937 gen;
    std::uniform_real_distribution<float> yPos{50.0f, 550.0f};
    std::uniform_real_distribution<float> enemySpeed{50.0f, 120.0f};
    
public:
    GraphicalRTypeGame() : gen(rd()) {
        initializeGraphics();
        initializeGame();
    }
    
    ~GraphicalRTypeGame() {
        if (graphicsBackend) {
            graphicsBackend->close();
        }
    }
    
    void initializeGraphics() {
        std::cout << "🎨 Initializing Graphics..." << std::endl;
        
        // Create SFML backend
        graphicsBackend = std::make_unique<graphics::SFMLBackend>();
        
        // Create window
        if (!graphicsBackend->createWindow(800, 600, "R-Type Game")) {
            throw std::runtime_error("Failed to create window");
        }
        
        // Set the backend for the render system
        set_graphics_backend(graphicsBackend.get());
        
        // Register the render system
        register_systems(gameRegistry);
        
        std::cout << "✅ Graphics initialized successfully!" << std::endl;
    }
    
    void initializeGame() {
        std::cout << "🚀 Initializing R-Type Game..." << std::endl;
        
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
        
        std::cout << "✅ Camera created" << std::endl;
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
            component::transform{100.0f, 300.0f, 0.0f, 1.0f, 1.0f});
        
        component::Drawable playerDrawable;
        playerDrawable.texturePath = "assets/player.gif";
        playerDrawable.tint = {255, 255, 255, 255};
        playerDrawable.visible = true;
        playerDrawable.layer = 2;
        playerDrawable.hasTextureRect = false;
        gameRegistry.emplace_component<component::Drawable>(player, playerDrawable);
        
        // Game logic components
        gameRegistry.emplace_component<LifeComponent>(player, LifeComponent{lives});
        gameRegistry.emplace_component<component::controllable>(player, component::controllable{});
        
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
            component::transform{x, y, 0.0f, 1.0f, 1.0f});
        
        component::Drawable enemyDrawable;
        enemyDrawable.texturePath = "assets/enemy.png";
        enemyDrawable.tint = {255, 100, 100, 255}; // Red tint for enemies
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
        // Input handling system
        gameRegistry.add_system([this](registry& reg) {
            handleInput();
            updatePlayerMovement(reg);
        });
        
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
                    
                    // Simple AI: slight tracking behavior
                    if (gameRegistry.get_components<PositionComponent>().has(player)) {
                        auto& playerPos = gameRegistry.get_components<PositionComponent>()[player];
                        
                        float yDiff = playerPos.y - pos.y;
                        if (std::abs(yDiff) > 50.0f) {
                            vel.vy = (yDiff > 0) ? 20.0f : -20.0f;
                        } else {
                            vel.vy *= 0.95f; // Gradual stop
                        }
                    }
                }
            }
        });
        
        // Cleanup system
        gameRegistry.add_system([this](registry& reg) {
            auto& positions = reg.get_components<PositionComponent>();
            
            for (size_t i = 0; i < positions.size(); ++i) {
                if (positions.has(i)) {
                    auto& pos = positions[i];
                    
                    // Remove entities that went off screen
                    if (pos.x < -100) {
                        reg.kill_entity(i);
                        enemies.erase(std::remove(enemies.begin(), enemies.end(), i), enemies.end());
                    }
                }
            }
        });
        
        // Collision detection system
        gameRegistry.add_system([this](registry& reg) {
            static float collisionCheckTimer = 0.0f;
            collisionCheckTimer += 0.016f;
            
            if (collisionCheckTimer >= 0.1f) { // Check collisions every 0.1 seconds
                checkCollisions(reg);
                collisionCheckTimer = 0.0f;
            }
        });
        
        std::cout << "✅ Game systems configured" << std::endl;
    }
    
    void handleInput() {
        if (!graphicsBackend || !graphicsBackend->isOpen()) return;
        
        // Simple input handling (you would replace this with proper SFML input)
        leftPressed = false;   // gameBackend->isKeyPressed(Key::Left)
        rightPressed = false;  // gameBackend->isKeyPressed(Key::Right)
        upPressed = false;     // gameBackend->isKeyPressed(Key::Up)
        downPressed = false;   // gameBackend->isKeyPressed(Key::Down)
        shootPressed = false;  // gameBackend->isKeyPressed(Key::Space)
        
        // For demo: automatic movement
        static float inputTime = 0.0f;
        inputTime += 0.016f;
        
        // Simulate some input patterns
        upPressed = std::sin(inputTime * 1.5f) > 0.3f;
        downPressed = std::sin(inputTime * 1.5f) < -0.3f;
    }
    
    void updatePlayerMovement(registry& reg) {
        if (!reg.get_components<VelocityComponent>().has(player)) return;
        
        auto& vel = reg.get_components<VelocityComponent>()[player];
        
        const float playerSpeed = 200.0f;
        
        vel.vx = 0.0f;
        vel.vy = 0.0f;
        
        if (leftPressed) vel.vx = -playerSpeed;
        if (rightPressed) vel.vx = playerSpeed;
        if (upPressed) vel.vy = -playerSpeed;
        if (downPressed) vel.vy = playerSpeed;
        
        // For demo: add some automatic movement
        static float time = 0.0f;
        time += 0.016f;
        vel.vy += std::sin(time * 2.0f) * 50.0f;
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
                
                if (distance < 40.0f) {
                    std::cout << "💥 COLLISION! Player hit Enemy " << i 
                             << " (distance: " << (int)distance << ")" << std::endl;
                    
                    // Damage player
                    if (reg.get_components<LifeComponent>().has(player)) {
                        auto& playerLife = reg.get_components<LifeComponent>()[player];
                        int currentLives = playerLife.getLives();
                        if (currentLives > 0) {
                            playerLife.setLives(currentLives - 1);
                            lives = playerLife.getLives();
                            std::cout << "💔 Player lost a life! Lives remaining: " << lives << std::endl;
                        }
                    }
                    
                    // Remove enemy
                    reg.kill_entity(i);
                    enemies.erase(std::remove(enemies.begin(), enemies.end(), i), enemies.end());
                }
            }
        }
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
        // Check game over conditions
        if (lives <= 0) {
            gameRunning = false;
            std::cout << "💀 GAME OVER! Final Score: " << score << std::endl;
            return;
        }
        
        // Update score
        score += 1;
        
        // Display status
        static float statusTimer = 0.0f;
        statusTimer += 0.016f;
        
        if (statusTimer >= 3.0f) {
            std::cout << "📊 Score: " << score << " | Lives: " << lives 
                     << " | Enemies: " << enemies.size() << " | Time: " << (int)gameTime << "s" << std::endl;
            statusTimer = 0.0f;
        }
    }
    
    void gameLoop() {
        std::cout << "\n🎮 Starting Graphical R-Type Game Loop..." << std::endl;
        std::cout << "Window: 800x600 | Controls: Automatic for demo" << std::endl;
        std::cout << "Close the window or press Ctrl+C to stop\n" << std::endl;
        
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
            
            // Stop after 60 seconds for demo
            if (gameTime > 60.0f) {
                gameRunning = false;
                std::cout << "\n🎉 Demo completed after 60 seconds!" << std::endl;
            }
        }
        
        std::cout << "\n📊 FINAL STATISTICS:" << std::endl;
        std::cout << "  • Final Score: " << score << std::endl;
        std::cout << "  • Lives Remaining: " << lives << std::endl;
        std::cout << "  • Enemies Active: " << enemies.size() << std::endl;
        std::cout << "  • Game Time: " << gameTime << " seconds" << std::endl;
    }
    
    void printGameInfo() {
        std::cout << "\n🎮 GRAPHICAL R-TYPE GAME" << std::endl;
        std::cout << "=========================" << std::endl;
        std::cout << "Using your complete system:" << std::endl;
        std::cout << "  • PhysicsSystem - Entity movement and physics" << std::endl;
        std::cout << "  • RenderSystem - SFML graphics rendering" << std::endl;
        std::cout << "  • ECS Architecture - Component management" << std::endl;
        std::cout << "\nGame Features:" << std::endl;
        std::cout << "  • Real-time graphics with SFML" << std::endl;
        std::cout << "  • Player ship with physics movement" << std::endl;
        std::cout << "  • Enemy AI with tracking behavior" << std::endl;
        std::cout << "  • Collision detection with life system" << std::endl;
        std::cout << "  • Dynamic enemy spawning" << std::endl;
        std::cout << "  • Score and life tracking" << std::endl;
        std::cout << "=========================" << std::endl;
    }
};

int main() {
    try {
        GraphicalRTypeGame game;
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
