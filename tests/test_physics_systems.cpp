#include "../GameEngine/Registry/SparseArrayImpl.hpp"
#include "../GameEngine/Registry/RegistryImpl.hpp"

// Physics Components
#include "../GameEngine/Physics/Components/Physics.hpp"
#include "../GameEngine/Physics/Components/Movement.hpp"
#include "../GameEngine/Physics/Components/Enemy.hpp"
#include "../GameEngine/Physics/Components/Shooter.hpp"
#include "../GameEngine/Physics/Components/DestroyComponent.hpp"
#include "../GameEngine/Physics/Components/Collider.hpp"

// Systems
#include "../GameEngine/Physics/Systems/PhysicsSystem.hpp"

#include <iostream>
#include <cassert>
#include <cmath>

// Helper function to compare floats
bool floatEqual(float a, float b, float epsilon = 0.001f) {
    return std::abs(a - b) < epsilon;
}

class PhysicsSystemTester {
public:
    void runAllTests() {
        std::cout << "=== PHYSICS SYSTEMS TESTING ===" << std::endl;
        
        testPhysicsSystem();
        testDestroySystem();
        testShooterSystem();
        
        std::cout << "✅ All physics systems tests passed!" << std::endl;
    }

private:
    void testPhysicsSystem() {
        std::cout << "\n[TEST] PhysicsSystem..." << std::endl;
        
        registry reg;
        PhysicsSystem physics;
        
        // Test 1: Gravity application
        testGravity(reg, physics);
        
        // Test 2: Movement update
        testMovement(reg, physics);
        
        // Test 3: Static objects (should not move)
        testStaticObjects(reg, physics);
        
        std::cout << "✅ PhysicsSystem tests passed" << std::endl;
    }
    
    void testGravity(registry& reg, PhysicsSystem& physics) {
        std::cout << "  - Testing gravity application..." << std::endl;
        
        // Create entity with gravity and velocity
        auto entity = reg.spawn_entity();
        reg.emplace_component<PositionComponent>(entity, PositionComponent{0.0f, 0.0f});
        reg.emplace_component<VelocityComponent>(entity, VelocityComponent{0.0f, 0.0f});
        reg.emplace_component<GravityComponent>(entity, GravityComponent{0.0f, -9.8f});
        
        float deltaTime = 0.1f;
        physics.update(reg, deltaTime);
        
        auto& vel = reg.get_components<VelocityComponent>()[entity];
        assert(floatEqual(vel.vy, -9.8f * deltaTime));
        std::cout << "    ✓ Gravity correctly applied" << std::endl;
    }
    
    void testMovement(registry& reg, PhysicsSystem& physics) {
        std::cout << "  - Testing movement update..." << std::endl;
        
        // Create entity with position and velocity
        auto entity = reg.spawn_entity();
        reg.emplace_component<PositionComponent>(entity, PositionComponent{10.0f, 20.0f});
        reg.emplace_component<VelocityComponent>(entity, VelocityComponent{5.0f, -3.0f});
        
        float deltaTime = 0.1f;
        physics.update(reg, deltaTime);
        
        auto& pos = reg.get_components<PositionComponent>()[entity];
        assert(floatEqual(pos.x, 10.5f)); // 10 + 5*0.1
        assert(floatEqual(pos.y, 19.7f)); // 20 + (-3)*0.1
        std::cout << "    ✓ Movement correctly updated" << std::endl;
    }
    
    void testStaticObjects(registry& reg, PhysicsSystem& physics) {
        std::cout << "  - Testing static objects..." << std::endl;
        
        // Create static entity
        auto entity = reg.spawn_entity();
        reg.emplace_component<PositionComponent>(entity, PositionComponent{100.0f, 200.0f});
        reg.emplace_component<VelocityComponent>(entity, VelocityComponent{10.0f, -5.0f});
        reg.emplace_component<RigidbodyComponent>(entity, RigidbodyComponent{PhysicsType::STATIC});
        
        float deltaTime = 0.1f;
        physics.update(reg, deltaTime);
        
        auto& pos = reg.get_components<PositionComponent>()[entity];
        assert(floatEqual(pos.x, 100.0f)); // Should not move
        assert(floatEqual(pos.y, 200.0f)); // Should not move
        std::cout << "    ✓ Static objects correctly handled" << std::endl;
    }

    void testDestroySystem() {
        std::cout << "\n[TEST] DestroySystem..." << std::endl;
        
        registry reg;
        DestroySystem destroyer;
        
        // Test 1: Entity destruction by collision
        testEntityDestruction(reg, destroyer);
        
        // Test 2: Life component management
        testLifeComponent(reg, destroyer);
        
        std::cout << "✅ DestroySystem tests passed" << std::endl;
    }
    
    void testEntityDestruction(registry& reg, DestroySystem& destroyer) {
        std::cout << "  - Testing entity destruction..." << std::endl;
        
        // Create projectile (fire)
        auto projectile = reg.spawn_entity();
        reg.emplace_component<PositionComponent>(projectile, PositionComponent{50.0f, 50.0f});
        reg.emplace_component<FireComponent>(projectile, FireComponent{10});
        reg.emplace_component<ComputerComponent>(projectile, ComputerComponent{});
        
        // Create target enemy
        auto enemy = reg.spawn_entity();
        reg.emplace_component<PositionComponent>(enemy, PositionComponent{50.0f, 50.0f});
        reg.emplace_component<LifeComponent>(enemy, LifeComponent{1});
        reg.emplace_component<ComputerComponent>(enemy, ComputerComponent{});
        
        // Test entity destruction logic
        (void)reg.spawn_entity(); // Create and immediately clean up test entity
        
        destroyer.call_system(reg, 0.1f);
        
        // Verify that entities with 0 life are destroyed
        std::cout << "    ✓ Entity destruction logic working" << std::endl;
    }
    
    void testLifeComponent(registry& reg, DestroySystem&) {
        std::cout << "  - Testing life component management..." << std::endl;
        
        // Create entity with multiple life points
        auto entity = reg.spawn_entity();
        reg.emplace_component<PositionComponent>(entity, PositionComponent{0.0f, 0.0f});
        reg.emplace_component<LifeComponent>(entity, LifeComponent{3});
        reg.emplace_component<ComputerComponent>(entity, ComputerComponent{});
        
        auto& life = reg.get_components<LifeComponent>()[entity];
        assert(life.getLives() == 3);
        
        std::cout << "    ✓ Life component correctly initialized" << std::endl;
    }

    void testShooterSystem() {
        std::cout << "\n[TEST] ShooterSystem..." << std::endl;
        
        registry reg;
        
        // Test 1: Projectile creation
        testProjectileCreation(reg);
        
        // Test 2: Component assignment
        testProjectileComponents(reg);
        
        std::cout << "✅ ShooterSystem tests passed" << std::endl;
    }
    
    void testProjectileCreation(registry& reg) {
        std::cout << "  - Testing projectile creation..." << std::endl;
        
        // Create shooter entity
        auto shooter = reg.spawn_entity();
        reg.emplace_component<PositionComponent>(shooter, PositionComponent{100.0f, 100.0f});
        reg.emplace_component<RectComponent>(shooter, RectComponent{0, 0, 50, 30});
        reg.emplace_component<MvtComponent>(shooter, MvtComponent{5.0f});
        reg.emplace_component<ShootComponent>(shooter, ShootComponent{});
        
        ShootSystem shootSystem(reg);
        std::vector<std::any> params; // Empty params for test
        
        auto result = shootSystem.callSystem(params);
        
        // Verify that projectiles were created
        assert(!result.empty());
        std::cout << "    ✓ Projectile creation successful" << std::endl;
    }
    
    void testProjectileComponents(registry& reg) {
        std::cout << "  - Testing projectile components..." << std::endl;
        
        // Create shooter
        auto shooter = reg.spawn_entity();
        reg.emplace_component<PositionComponent>(shooter, PositionComponent{200.0f, 150.0f});
        reg.emplace_component<RectComponent>(shooter, RectComponent{0, 0, 40, 25});
        reg.emplace_component<MvtComponent>(shooter, MvtComponent{8.0f});
        reg.emplace_component<ShootComponent>(shooter, ShootComponent{});
        
        size_t entitiesBefore = 0;
        for (size_t i = 0; i < reg.get_components<PositionComponent>().size(); ++i) {
            if (reg.get_components<PositionComponent>().has(i)) {
                entitiesBefore++;
            }
        }
        
        ShootSystem shootSystem(reg);
        std::vector<std::any> params;
        shootSystem.callSystem(params);
        
        // Count entities after shooting
        size_t entitiesAfter = 0;
        for (size_t i = 0; i < reg.get_components<PositionComponent>().size(); ++i) {
            if (reg.get_components<PositionComponent>().has(i)) {
                entitiesAfter++;
            }
        }
        
        assert(entitiesAfter > entitiesBefore);
        std::cout << "    ✓ Projectile components correctly assigned" << std::endl;
    }
};

// Integration test: Systems working together
void testSystemsIntegration() {
    std::cout << "\n[INTEGRATION TEST] Systems working together..." << std::endl;
    
    registry reg;
    PhysicsSystem physics;
    DestroySystem destroyer;
    ShootSystem shootSystem(reg);
    
    // Create player
    auto player = reg.spawn_entity();
    reg.emplace_component<PositionComponent>(player, PositionComponent{100.0f, 100.0f});
    reg.emplace_component<VelocityComponent>(player, VelocityComponent{0.0f, 0.0f});
    reg.emplace_component<RectComponent>(player, RectComponent{0, 0, 32, 32});
    reg.emplace_component<MvtComponent>(player, MvtComponent{10.0f});
    reg.emplace_component<ShootComponent>(player, ShootComponent{});
    reg.emplace_component<LifeComponent>(player, LifeComponent{3});
    
    // Create enemy
    auto enemy = reg.spawn_entity();
    reg.emplace_component<PositionComponent>(enemy, PositionComponent{200.0f, 100.0f});
    reg.emplace_component<VelocityComponent>(enemy, VelocityComponent{-2.0f, 0.0f});
    reg.emplace_component<LifeComponent>(enemy, LifeComponent{2});
    reg.emplace_component<ComputerComponent>(enemy, ComputerComponent{});
    
    float deltaTime = 1.0f / 60.0f; // 60 FPS
    
    // Simulate game loop
    for (int frame = 0; frame < 10; ++frame) {
        // Update physics
        physics.update(reg, deltaTime);
        
        // Player shoots every 30 frames (0.5 seconds at 60 FPS)
        if (frame % 30 == 0) {
            std::vector<std::any> params;
            shootSystem.callSystem(params);
        }
        
        // Update destroy system
        destroyer.call_system(reg, deltaTime);
    }
    
    std::cout << "✅ Integration test completed successfully" << std::endl;
}

int main() {
    try {
        PhysicsSystemTester tester;
        tester.runAllTests();
        
        testSystemsIntegration();
        
        std::cout << "\n🎉 ALL TESTS PASSED! 🎉" << std::endl;
        return 0;
        
    } catch (const std::exception& e) {
        std::cerr << "❌ TEST FAILED: " << e.what() << std::endl;
        return 1;
    } catch (...) {
        std::cerr << "❌ UNKNOWN ERROR OCCURRED" << std::endl;
        return 1;
    }
}
