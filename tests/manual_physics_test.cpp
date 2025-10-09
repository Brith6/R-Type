// Simple manual tests for individual systems
#include <iostream>
#include <cassert>

// Include necessary components
#include "../GameEngine/Registry/SparseArrayImpl.hpp"
#include "../GameEngine/Registry/RegistryImpl.hpp"
#include "../GameEngine/Physics/Components/Physics.hpp"
#include "../GameEngine/Physics/Components/Movement.hpp"
#include "../GameEngine/Physics/Components/Enemy.hpp"
#include "../GameEngine/Physics/Components/Shooter.hpp"
#include "../GameEngine/Physics/Components/DestroyComponent.hpp"

// Systems
#include "../GameEngine/Physics/Systems/PhysicsSystem.hpp"

void manual_test_physics() {
    std::cout << "\n=== MANUAL TEST: PhysicsSystem ===" << std::endl;
    
    registry reg;
    PhysicsSystem physics;
    
    // Create a falling object
    auto entity = reg.spawn_entity();
    reg.emplace_component<PositionComponent>(entity, PositionComponent{0.0f, 100.0f});
    reg.emplace_component<VelocityComponent>(entity, VelocityComponent{5.0f, 0.0f});
    reg.emplace_component<GravityComponent>(entity, GravityComponent{0.0f, -9.8f});
    
    std::cout << "Initial state:" << std::endl;
    auto& pos = reg.get_components<PositionComponent>()[entity];
    auto& vel = reg.get_components<VelocityComponent>()[entity];
    std::cout << "  Position: (" << pos.x << ", " << pos.y << ")" << std::endl;
    std::cout << "  Velocity: (" << vel.vx << ", " << vel.vy << ")" << std::endl;
    
    // Update physics for 1 second
    float deltaTime = 0.016f; // ~60 FPS
    for (int i = 0; i < 60; ++i) {
        physics.update(reg, deltaTime);
    }
    
    std::cout << "After 1 second:" << std::endl;
    std::cout << "  Position: (" << pos.x << ", " << pos.y << ")" << std::endl;
    std::cout << "  Velocity: (" << vel.vx << ", " << vel.vy << ")" << std::endl;
    
    // Verify expected behavior
    assert(pos.x > 0.0f); // Should have moved right
    assert(pos.y < 100.0f); // Should have fallen
    assert(vel.vy < 0.0f); // Should be falling
    
    std::cout << "✅ PhysicsSystem working correctly!" << std::endl;
}

void manual_test_shooter() {
    std::cout << "\n=== MANUAL TEST: ShooterSystem ===" << std::endl;
    
    registry reg;
    
    // Create shooter
    auto shooter = reg.spawn_entity();
    reg.emplace_component<PositionComponent>(shooter, PositionComponent{100.0f, 200.0f});
    reg.emplace_component<RectComponent>(shooter, RectComponent{0, 0, 32, 32});
    reg.emplace_component<MvtComponent>(shooter, MvtComponent{10.0f});
    reg.emplace_component<ShootComponent>(shooter, ShootComponent{});
    
    std::cout << "Shooter created at position (100, 200)" << std::endl;
    
    // Count entities before shooting
    size_t entitiesBefore = 0;
    for (size_t i = 0; i < reg.get_components<PositionComponent>().size(); ++i) {
        if (reg.get_components<PositionComponent>().has(i)) {
            entitiesBefore++;
        }
    }
    std::cout << "Entities before shooting: " << entitiesBefore << std::endl;
    
    // Create and use shoot system
    ShootSystem shootSystem(reg);
    std::vector<std::any> params;
    auto results = shootSystem.callSystem(params);
    
    // Count entities after shooting
    size_t entitiesAfter = 0;
    for (size_t i = 0; i < reg.get_components<PositionComponent>().size(); ++i) {
        if (reg.get_components<PositionComponent>().has(i)) {
            entitiesAfter++;
        }
    }
    std::cout << "Entities after shooting: " << entitiesAfter << std::endl;
    std::cout << "Projectiles info returned: " << results.size() << " projectiles" << std::endl;
    
    assert(entitiesAfter > entitiesBefore);
    std::cout << "✅ ShooterSystem working correctly!" << std::endl;
}

void manual_test_destroy() {
    std::cout << "\n=== MANUAL TEST: DestroySystem ===" << std::endl;
    
    registry reg;
    DestroySystem destroyer;
    
    // Create entities for destruction test
    auto projectile = reg.spawn_entity();
    reg.emplace_component<PositionComponent>(projectile, PositionComponent{50.0f, 50.0f});
    reg.emplace_component<FireComponent>(projectile, FireComponent{10});
    reg.emplace_component<ComputerComponent>(projectile, ComputerComponent{});
    
    auto target = reg.spawn_entity();
    reg.emplace_component<PositionComponent>(target, PositionComponent{50.0f, 50.0f});
    reg.emplace_component<LifeComponent>(target, LifeComponent{1});
    reg.emplace_component<ComputerComponent>(target, ComputerComponent{});
    
    std::cout << "Created projectile and target at same position" << std::endl;
    std::cout << "Target life: " << reg.get_components<LifeComponent>()[target].getLives() << std::endl;
    
    // Run destroy system
    destroyer.call_system(reg, 0.1f);
    
    std::cout << "✅ DestroySystem executed (check collision logic)" << std::endl;
}

void demo_game_simulation() {
    std::cout << "\n=== GAME SIMULATION DEMO ===" << std::endl;
    
    registry reg;
    PhysicsSystem physics;
    DestroySystem destroyer;
    ShootSystem shootSystem(reg);
    
    // Create player
    auto player = reg.spawn_entity();
    reg.emplace_component<PositionComponent>(player, PositionComponent{50.0f, 300.0f});
    reg.emplace_component<VelocityComponent>(player, VelocityComponent{0.0f, 0.0f});
    reg.emplace_component<RectComponent>(player, RectComponent{0, 0, 32, 32});
    reg.emplace_component<MvtComponent>(player, MvtComponent{15.0f});
    reg.emplace_component<ShootComponent>(player, ShootComponent{});
    reg.emplace_component<LifeComponent>(player, LifeComponent{3});
    
    // Create enemy
    auto enemy = reg.spawn_entity();
    reg.emplace_component<PositionComponent>(enemy, PositionComponent{400.0f, 300.0f});
    reg.emplace_component<VelocityComponent>(enemy, VelocityComponent{-5.0f, 0.0f});
    reg.emplace_component<LifeComponent>(enemy, LifeComponent{2});
    reg.emplace_component<ComputerComponent>(enemy, ComputerComponent{});
    
    std::cout << "Game setup:" << std::endl;
    std::cout << "  Player at (50, 300)" << std::endl;
    std::cout << "  Enemy at (400, 300) moving left" << std::endl;
    
    float deltaTime = 1.0f / 60.0f;
    
    for (int frame = 0; frame < 180; ++frame) { // 3 seconds at 60 FPS
        // Update physics
        physics.update(reg, deltaTime);
        
        // Player shoots every 30 frames (0.5 seconds)
        if (frame % 30 == 0) {
            std::vector<std::any> params;
            auto projectiles = shootSystem.callSystem(params);
            if (!projectiles.empty()) {
                std::cout << "Frame " << frame << ": Player shoots! (" << projectiles.size() << " projectiles)" << std::endl;
            }
        }
        
        // Check destroy system
        destroyer.call_system(reg, deltaTime);
        
        // Print positions every second
        if (frame % 60 == 0) {
            auto& playerPos = reg.get_components<PositionComponent>()[player];
            if (reg.get_components<PositionComponent>().has(enemy)) {
                auto& enemyPos = reg.get_components<PositionComponent>()[enemy];
                std::cout << "Frame " << frame << ": Player(" << playerPos.x << ", " << playerPos.y 
                         << "), Enemy(" << enemyPos.x << ", " << enemyPos.y << ")" << std::endl;
            } else {
                std::cout << "Frame " << frame << ": Enemy destroyed!" << std::endl;
            }
        }
    }
    
    std::cout << "✅ Game simulation completed!" << std::endl;
}

int main() {
    std::cout << "=== PHYSICS SYSTEMS MANUAL TESTING ===" << std::endl;
    
    try {
        manual_test_physics();
        manual_test_shooter();
        manual_test_destroy();
        demo_game_simulation();
        
        std::cout << "\n🎉 ALL MANUAL TESTS COMPLETED SUCCESSFULLY! 🎉" << std::endl;
        return 0;
        
    } catch (const std::exception& e) {
        std::cerr << "❌ ERROR: " << e.what() << std::endl;
        return 1;
    } catch (...) {
        std::cerr << "❌ UNKNOWN ERROR" << std::endl;
        return 1;
    }
}
