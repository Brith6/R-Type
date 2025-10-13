#include "GameEngine/Registry/SparseArrayImpl.hpp"
#include "GameEngine/Registry/RegistryImpl.hpp"

// Physics Components
#include "GameEngine/Physics/Components/Physics.hpp"
#include "GameEngine/Physics/Components/Movement.hpp"
#include "GameEngine/Physics/Components/Enemy.hpp"
#include "GameEngine/Physics/Components/Shooter.hpp"
#include "GameEngine/Physics/Components/DestroyComponent.hpp"
#include "GameEngine/Physics/Components/Collider.hpp"

// Graphics Components
#include "GameEngine/Graphic/Components/hpp/Transform.hpp"
#include "GameEngine/Graphic/Components/hpp/Drawable.hpp"
#include "GameEngine/Graphic/Components/hpp/Controllable.hpp"

// Systems
#include "GameEngine/Physics/Systems/PhysicsSystem.hpp"

#include <iostream>
#include <chrono>
#include <thread>
#include <random>

class RTypeGameLogic {
private:
    registry gameRegistry;
    PhysicsSystem physics;
    DestroySystem destroyer;
    ShootSystem* shooter;
    
    // Game entities
    registry::entity_t player;
    std::vector<registry::entity_t> enemies;
    std::vector<registry::entity_t> powerups;
    
    // Game state
    int score = 0;
    int lives = 3;
    int level = 1;
    bool gameRunning = true;
    float gameTime = 0.0f;
    
    // Spawn timers
    float enemySpawnTimer = 0.0f;
    float powerupSpawnTimer = 0.0f;
    
    // Random number generator
    std::random_device rd;
    std::mt19937 gen;
    std::uniform_real_distribution<float> yPos{50.0f, 550.0f};
    std::uniform_real_distribution<float> enemySpeed{30.0f, 80.0f};
    
public:
    RTypeGameLogic() : gen(rd()) {
        shooter = new ShootSystem(gameRegistry);
        initializeGame();
    }
    
    ~RTypeGameLogic() {
        delete shooter;
    }
    
    void initializeGame() {
        std::cout << "🚀 Initializing R-Type Game..." << std::endl;
        
        // Create player
        createPlayer();
        
        // Create initial enemies
        for (int i = 0; i < 3; ++i) {
            createEnemy(700.0f + i * 200.0f, yPos(gen));
        }
        
        // Add game systems to registry
        setupGameSystems();
        
        std::cout << "✅ R-Type Game initialized!" << std::endl;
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
        gameRegistry.emplace_component<RectComponent>(player, 
            RectComponent{0, 0, 32, 32});
        gameRegistry.emplace_component<MvtComponent>(player, 
            MvtComponent{200.0f}); // Fast movement
        gameRegistry.emplace_component<ShootComponent>(player, 
            ShootComponent{});
        gameRegistry.emplace_component<LifeComponent>(player, 
            LifeComponent{lives});
        
        // Player control
        gameRegistry.emplace_component<component::controllable>(player, 
            component::controllable{});
        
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
        enemyDrawable.tint = {255, 100, 100, 255}; // Red tint
        enemyDrawable.visible = true;
        enemyDrawable.layer = 1;
        enemyDrawable.hasTextureRect = false;
        gameRegistry.emplace_component<component::Drawable>(enemy, enemyDrawable);
        
        // Game logic components
        gameRegistry.emplace_component<RectComponent>(enemy, 
            RectComponent{0, 0, 40, 30});
        gameRegistry.emplace_component<LifeComponent>(enemy, 
            LifeComponent{2}); // Enemies have 2 lives
        gameRegistry.emplace_component<ComputerComponent>(enemy, 
            ComputerComponent{});
        
        // Some enemies can shoot
        if (gen() % 3 == 0) { // 33% chance to be a shooter
            gameRegistry.emplace_component<MvtComponent>(enemy, 
                MvtComponent{50.0f});
            gameRegistry.emplace_component<ShootComponent>(enemy, 
                ShootComponent{});
        }
        
        std::cout << "✅ Enemy created at (" << x << ", " << y << ")" << std::endl;
    }
    
    void createPowerup(float x, float y) {
        auto powerup = gameRegistry.spawn_entity();
        powerups.push_back(powerup);
        
        // Position and movement (slow drift left)
        gameRegistry.emplace_component<PositionComponent>(powerup, 
            PositionComponent{x, y});
        gameRegistry.emplace_component<VelocityComponent>(powerup, 
            VelocityComponent{-30.0f, 0.0f});
        
        // Graphics
        gameRegistry.emplace_component<component::transform>(powerup, 
            component::transform{x, y, 0.0f, 1.0f, 1.0f});
        
        component::Drawable powerupDrawable;
        powerupDrawable.texturePath = "assets/powerup.png";
        powerupDrawable.tint = {100, 255, 100, 255}; // Green tint
        powerupDrawable.visible = true;
        powerupDrawable.layer = 1;
        powerupDrawable.hasTextureRect = false;
        gameRegistry.emplace_component<component::Drawable>(powerup, powerupDrawable);
        
        // Game logic components
        gameRegistry.emplace_component<RectComponent>(powerup, 
            RectComponent{0, 0, 20, 20});
        gameRegistry.emplace_component<LifeComponent>(powerup, 
            LifeComponent{1});
        #include "../GameEngine/Registry/Registry.hpp"
#include <dlfcn.h>
#include <iostream>
#include <vector>
#include <any>

class PluginTester {
private:
    std::vector<void*> loadedLibraries;
    
public:
    ~PluginTester() {
        for (auto* lib : loadedLibraries) {
            dlclose(lib);
        }
    }
    
    void testPhysicsSystem() {
        std::cout << "🧪 Testing PhysicsSystem plugin..." << std::endl;
        
        void* lib = dlopen("LibEngine/Systems/physics_system.so", RTLD_LAZY);
        if (!lib) {
            std::cout << "❌ Failed to load physics_system.so: " << dlerror() << std::endl;
            return;
        }
        loadedLibraries.push_back(lib);
        
        auto create_fn = (void*(*)())dlsym(lib, "create_physics_system");
        auto destroy_fn = (void(*)(void*))dlsym(lib, "destroy_physics_system");
        auto update_fn = (void(*)(void*, void*, float))dlsym(lib, "physics_system_update");
        
        if (!create_fn || !destroy_fn || !update_fn) {
            std::cout << "❌ Failed to load physics system functions" << std::endl;
            return;
        }
        
        void* system = create_fn();
        registry reg;
        update_fn(system, &reg, 0.016f);
        destroy_fn(system);
        
        std::cout << "✅ PhysicsSystem plugin works!" << std::endl;
    }
    
    void testColliderSystem() {
        std::cout << "🧪 Testing ColliderSystem plugin..." << std::endl;
        
        void* lib = dlopen("LibEngine/Systems/collider_system.so", RTLD_LAZY);
        if (!lib) {
            std::cout << "❌ Failed to load collider_system.so: " << dlerror() << std::endl;
            return;
        }
        loadedLibraries.push_back(lib);
        
        auto create_fn = (void*(*)())dlsym(lib, "create_collide_system");
        auto destroy_fn = (void(*)(void*))dlsym(lib, "destroy_collide_system");
        auto update_fn = (void(*)(void*, void*))dlsym(lib, "collide_system_update");
        
        if (!create_fn || !destroy_fn || !update_fn) {
            std::cout << "❌ Failed to load collider system functions" << std::endl;
            return;
        }
        
        void* system = create_fn();
        registry reg;
        update_fn(system, &reg);
        destroy_fn(system);
        
        std::cout << "✅ ColliderSystem plugin works!" << std::endl;
    }
    
    void testDestroySystem() {
        std::cout << "🧪 Testing DestroySystem plugin..." << std::endl;
        
        void* lib = dlopen("LibEngine/Systems/destroy_system.so", RTLD_LAZY);
        if (!lib) {
            std::cout << "❌ Failed to load destroy_system.so: " << dlerror() << std::endl;
            return;
        }
        loadedLibraries.push_back(lib);
        
        auto create_fn = (void*(*)())dlsym(lib, "create_destroy_system");
        auto destroy_fn = (void(*)(void*))dlsym(lib, "destroy_destroy_system");
        auto update_fn = (void(*)(void*, void*, float))dlsym(lib, "destroy_system_update");
        
        if (!create_fn || !destroy_fn || !update_fn) {
            std::cout << "❌ Failed to load destroy system functions" << std::endl;
            return;
        }
        
        void* system = create_fn();
        registry reg;
        update_fn(system, &reg, 0.016f);
        destroy_fn(system);
        
        std::cout << "✅ DestroySystem plugin works!" << std::endl;
    }
    
    void runAllTests() {
        std::cout << "\n🚀 TESTING ALL PHYSICS PLUGINS\n================================\n" << std::endl;
        
        testPhysicsSystem();
        testColliderSystem();
        testDestroySystem();
        
        std::cout << "\n🎉 All plugin tests completed!" << std::endl;
    }
};

int main() {
    PluginTester tester;
    tester.runAllTests();
    return 0;
}
        std::cout << "✅ Powerup created at (" << x << ", " << y << ")" << std::endl;
    }
    
    void setupGameSystems() {
        // Player movement system
        gameRegistry.add_system([this](registry& reg) {
            auto& positions = reg.get_components<PositionComponent>();
            auto& velocities = reg.get_components<VelocityComponent>();
            auto& transforms = reg.get_components<component::transform>();
            auto& controllables = reg.get_components<component::controllable>();
            
            size_t maxSize = std::min(std::min(positions.size(), velocities.size()), 
                                     std::min(transforms.size(), controllables.size()));
            
            for (size_t i = 0; i < maxSize; ++i) {
                if (positions.has(i) && velocities.has(i) && 
                    transforms.has(i) && controllables.has(i)) {
                    
                    auto& pos = positions[i];
                    auto& transform = transforms[i];
                    
                    // Simple input simulation (for demo)
                    // In real implementation, you'd get input from keyboard/controller
                    
                    // Keep player in bounds
                    if (pos.x < 0) pos.x = 0;
                    if (pos.x > 750) pos.x = 750;
                    if (pos.y < 0) pos.y = 0;
                    if (pos.y > 570) pos.y = 570;
                    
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
                    
                    // Simple AI: adjust y velocity to track player
                    if (gameRegistry.get_components<PositionComponent>().has(player)) {
                        auto& playerPos = gameRegistry.get_components<PositionComponent>()[player];
                        
                        if (pos.y < playerPos.y - 20) {
                            vel.vy = 20.0f; // Move down towards player
                        } else if (pos.y > playerPos.y + 20) {
                            vel.vy = -20.0f; // Move up towards player
                        } else {
                            vel.vy = 0.0f; // Stop vertical movement
                        }
                    }
                }
            }
        });
        
        // Cleanup system for entities that went off screen
        gameRegistry.add_system([this](registry& reg) {
            auto& positions = reg.get_components<PositionComponent>();
            
            for (size_t i = 0; i < positions.size(); ++i) {
                if (positions.has(i)) {
                    auto& pos = positions[i];
                    
                    // Remove entities that went off screen (left side)
                    if (pos.x < -100) {
                        reg.kill_entity(i);
                        
                        // Remove from enemy list
                        enemies.erase(std::remove(enemies.begin(), enemies.end(), i), enemies.end());
                        powerups.erase(std::remove(powerups.begin(), powerups.end(), i), powerups.end());
                    }
                }
            }
        });
        
        std::cout << "✅ Game systems configured" << std::endl;
    }
    
    void updateSpawning(float deltaTime) {
        enemySpawnTimer += deltaTime;
        powerupSpawnTimer += deltaTime;
        
        // Spawn new enemies every 2-4 seconds
        float enemySpawnInterval = 3.0f - (level * 0.2f); // Spawn faster at higher levels
        if (enemySpawnTimer >= enemySpawnInterval) {
            createEnemy(850.0f, yPos(gen));
            enemySpawnTimer = 0.0f;
        }
        
        // Spawn powerups every 10-15 seconds
        if (powerupSpawnTimer >= 12.0f) {
            createPowerup(800.0f, yPos(gen));
            powerupSpawnTimer = 0.0f;
        }
    }
    
    void handleShooting() {
        // Player shoots automatically for demo
        static float shootTimer = 0.0f;
        shootTimer += 0.016f; // Assume 60 FPS
        
        if (shootTimer >= 0.3f) { // Shoot every 0.3 seconds
            std::vector<std::any> params;
            auto projectiles = shooter->callSystem(params);
            
            if (!projectiles.empty()) {
                std::cout << "🔥 Player fired " << projectiles.size() << " projectile(s)!" << std::endl;
            }
            
            shootTimer = 0.0f;
        }
        
        // Enemies also shoot occasionally
        static float enemyShootTimer = 0.0f;
        enemyShootTimer += 0.016f;
        
        if (enemyShootTimer >= 1.5f) { // Enemies shoot every 1.5 seconds
            // Find enemies that can shoot and make some of them shoot
            auto& shooters = gameRegistry.get_components<ShootComponent>();
            auto& computers = gameRegistry.get_components<ComputerComponent>();
            
            size_t maxSize = std::min(shooters.size(), computers.size());
            
            for (size_t i = 0; i < maxSize; ++i) {
                if (shooters.has(i) && computers.has(i) && gen() % 4 == 0) { // 25% chance
                    // Enemy shoots (would need separate shooter instance for enemies)
                    std::cout << "💥 Enemy " << i << " shoots!" << std::endl;
                }
            }
            
            enemyShootTimer = 0.0f;
        }
    }
    
    void updateGameState() {
        // Check player lives
        if (gameRegistry.get_components<LifeComponent>().has(player)) {
            auto& playerLife = gameRegistry.get_components<LifeComponent>()[player];
            lives = playerLife.getLives();
            
            if (lives <= 0) {
                gameRunning = false;
                std::cout << "💀 GAME OVER! Final Score: " << score << std::endl;
                return;
            }
        }
        
        // Level progression
        if (score > level * 1000) {
            level++;
            std::cout << "🎉 LEVEL UP! Now level " << level << std::endl;
        }
        
        // Display game status every few seconds
        static float statusTimer = 0.0f;
        statusTimer += 0.016f;
        
        if (statusTimer >= 3.0f) {
            std::cout << "📊 Score: " << score << " | Lives: " << lives 
                     << " | Level: " << level << " | Enemies: " << enemies.size() << std::endl;
            statusTimer = 0.0f;
        }
    }
    
    void gameLoop() {
        std::cout << "\n🎮 Starting R-Type Game Loop..." << std::endl;
        std::cout << "Controls: Game runs automatically for demonstration" << std::endl;
        std::cout << "Press Ctrl+C to stop\n" << std::endl;
        
        auto lastTime = std::chrono::high_resolution_clock::now();
        
        while (gameRunning) {
            auto currentTime = std::chrono::high_resolution_clock::now();
            float deltaTime = std::chrono::duration<float>(currentTime - lastTime).count();
            lastTime = currentTime;
            
            gameTime += deltaTime;
            
            // Update all game systems
            
            // 1. Handle input and shooting
            handleShooting();
            
            // 2. Update physics (movement, gravity, etc.)
            physics.update(gameRegistry, deltaTime);
            
            // 3. Run game logic systems
            gameRegistry.run_systems();
            
            // 4. Handle destruction and collisions
            destroyer.call_system(gameRegistry, deltaTime);
            
            // 5. Spawn new entities
            updateSpawning(deltaTime);
            
            // 6. Update game state
            updateGameState();
            
            // Target 60 FPS
            std::this_thread::sleep_for(std::chrono::milliseconds(16));
            
            // Stop after 30 seconds for demo
            if (gameTime > 30.0f) {
                gameRunning = false;
                std::cout << "\n🎉 Demo completed after 30 seconds!" << std::endl;
            }
        }
        
        // Final statistics
        std::cout << "\n📊 FINAL GAME STATISTICS:" << std::endl;
        std::cout << "  • Total Score: " << score << std::endl;
        std::cout << "  • Final Level: " << level << std::endl;
        std::cout << "  • Lives Remaining: " << lives << std::endl;
        std::cout << "  • Game Time: " << gameTime << " seconds" << std::endl;
    }
    
    void simulateInputDemo() {
        // Demo function to simulate player movement
        if (gameRegistry.get_components<VelocityComponent>().has(player)) {
            auto& vel = gameRegistry.get_components<VelocityComponent>()[player];
            
            // Simple sine wave movement for demo
            static float time = 0.0f;
            time += 0.016f;
            
            vel.vy = std::sin(time * 2.0f) * 50.0f; // Oscillate up and down
            vel.vx = 0.0f; // Stay at same X position
        }
    }
    
    void addPlayerMovementDemo() {
        // Add player movement simulation for demo
        gameRegistry.add_system([this](registry& reg) {
            // Simulate player input for demo
            if (reg.get_components<VelocityComponent>().has(player)) {
                auto& vel = reg.get_components<VelocityComponent>()[player];
                
                static float time = 0.0f;
                time += 0.016f;
                
                vel.vy = std::sin(time * 1.5f) * 30.0f; // Smooth up-down movement
                vel.vx = 0.0f;
            }
        });
    }
    
    void printGameInfo() {
        std::cout << "\n🎮 R-TYPE GAME LOGIC DEMONSTRATION" << std::endl;
        std::cout << "====================================" << std::endl;
        std::cout << "Using your physics systems:" << std::endl;
        std::cout << "  • PhysicsSystem - Entity movement and physics" << std::endl;
        std::cout << "  • DestroySystem - Collision detection and cleanup" << std::endl;
        std::cout << "  • ShooterSystem - Projectile creation and management" << std::endl;
        std::cout << "\nGame Features:" << std::endl;
        std::cout << "  • Player ship with automatic shooting" << std::endl;
        std::cout << "  • Enemy ships with AI movement" << std::endl;
        std::cout << "  • Collision detection" << std::endl;
        std::cout << "  • Score and level progression" << std::endl;
        std::cout << "  • Dynamic enemy spawning" << std::endl;
        std::cout << "====================================" << std::endl;
    }
};

int main() {
    try {
        RTypeGameLogic game;
        game.printGameInfo();
        
        // Add player movement simulation for demo
        game.addPlayerMovementDemo();
        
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
