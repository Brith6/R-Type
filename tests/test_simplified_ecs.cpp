#include "../GameEngine/Registry/SparseArrayImpl.hpp"
#include "../GameEngine/Registry/RegistryImpl.hpp"

// Only use existing components
#include "../GameEngine/Graphic/Components/hpp/Transform.hpp"
#include "../GameEngine/Graphic/Components/hpp/Drawable.hpp"

#include <iostream>
#include <cassert>

void test_basic_registry() {
    std::cout << "=== BASIC REGISTRY TEST ===" << std::endl;
    
    registry reg;
    
    // Test entity creation
    auto entity1 = reg.spawn_entity();
    auto entity2 = reg.spawn_entity();
    
    std::cout << "Created entities: " << entity1 << ", " << entity2 << std::endl;
    
    // Test component addition
    reg.emplace_component<component::transform>(entity1, component::transform{100.0f, 200.0f, 0.0f, 1.0f, 1.0f});
    
    component::Drawable drawable;
    drawable.texturePath = "test.png";
    drawable.tint = {255, 255, 255, 255};
    drawable.visible = true;
    drawable.layer = 0;
    drawable.hasTextureRect = false;
    drawable.textureRect = {0, 0, 0, 0};
    reg.emplace_component<component::Drawable>(entity1, drawable);
    
    auto& transforms = reg.get_components<component::transform>();
    auto& drawables = reg.get_components<component::Drawable>();
    
    assert(transforms.has(entity1));
    assert(drawables.has(entity1));
    assert(!transforms.has(entity2));
    
    auto& t = transforms[entity1];
    std::cout << "Transform position: (" << t._x << ", " << t._y << ")" << std::endl;
    
    std::cout << "✅ Basic registry operations working!" << std::endl;
}

void test_system_execution() {
    std::cout << "\n=== SYSTEM EXECUTION TEST ===" << std::endl;
    
    registry reg;
    
    // Create some entities
    auto entity = reg.spawn_entity();
    reg.emplace_component<component::transform>(entity, component::transform{0.0f, 0.0f, 0.0f, 1.0f, 1.0f});
    
    // Test system addition
    bool systemCalled = false;
    reg.add_system([&systemCalled](registry& r) {
        systemCalled = true;
        std::cout << "System executed with registry containing entities" << std::endl;
        
        auto& transforms = r.get_components<component::transform>();
        for (size_t i = 0; i < transforms.size(); ++i) {
            if (transforms.has(i)) {
                std::cout << "  Found entity " << i << " with transform" << std::endl;
            }
        }
    });
    
    // Run systems
    reg.run_systems();
    
    assert(systemCalled);
    std::cout << "✅ System execution working!" << std::endl;
}

void simulate_simple_movement() {
    std::cout << "\n=== SIMPLE MOVEMENT SIMULATION ===" << std::endl;
    
    registry reg;
    
    // Create a moving object
    auto player = reg.spawn_entity();
    reg.emplace_component<component::transform>(player, component::transform{100.0f, 100.0f, 0.0f, 1.0f, 1.0f});
    component::Drawable playerDrawable;
    playerDrawable.texturePath = "player.png";
    playerDrawable.tint = {255, 255, 255, 255};
    playerDrawable.visible = true;
    playerDrawable.layer = 1;
    playerDrawable.hasTextureRect = false;
    playerDrawable.textureRect = {0, 0, 0, 0};
    reg.emplace_component<component::Drawable>(player, playerDrawable);
    
    // Add movement system
    reg.add_system([](registry& r) {
        auto& transforms = r.get_components<component::transform>();
        
        for (size_t i = 0; i < transforms.size(); ++i) {
            if (transforms.has(i)) {
                auto& t = transforms[i];
                // Simple movement: move right
                t._x += 1.0f;
            }
        }
    });
    
    auto& transform = reg.get_components<component::transform>()[player];
    float initialX = transform._x;
    
    // Simulate 10 frames
    for (int frame = 0; frame < 10; ++frame) {
        reg.run_systems();
        std::cout << "Frame " << frame << ": Player at x=" << transform._x << std::endl;
    }
    
    assert(transform._x > initialX);
    std::cout << "✅ Movement simulation working!" << std::endl;
}

void test_entity_lifecycle() {
    std::cout << "\n=== ENTITY LIFECYCLE TEST ===" << std::endl;
    
    registry reg;
    
    // Create multiple entities
    std::vector<registry::entity_t> entities;
    for (int i = 0; i < 5; ++i) {
        auto entity = reg.spawn_entity();
        entities.push_back(entity);
        reg.emplace_component<component::transform>(entity, component::transform{i * 10.0f, i * 20.0f, 0.0f, 1.0f, 1.0f});
    }
    
    std::cout << "Created " << entities.size() << " entities" << std::endl;
    
    // Kill some entities
    reg.kill_entity(entities[1]);
    reg.kill_entity(entities[3]);
    
    auto& transforms = reg.get_components<component::transform>();
    assert(transforms.has(entities[0]));
    assert(!transforms.has(entities[1])); // Should be killed
    assert(transforms.has(entities[2]));
    assert(!transforms.has(entities[3])); // Should be killed
    assert(transforms.has(entities[4]));
    
    std::cout << "✅ Entity lifecycle working!" << std::endl;
}

void demonstrate_ecs_architecture() {
    std::cout << "\n=== ECS ARCHITECTURE DEMO ===" << std::endl;
    
    registry reg;
    
    // Create different types of entities
    auto staticObject = reg.spawn_entity();
    reg.emplace_component<component::transform>(staticObject, component::transform{0.0f, 0.0f, 0.0f, 1.0f, 1.0f});
    component::Drawable staticDrawable;
    staticDrawable.texturePath = "wall.png";
    staticDrawable.tint = {255, 255, 255, 255};
    staticDrawable.visible = true;
    staticDrawable.layer = 0;
    staticDrawable.hasTextureRect = false;
    staticDrawable.textureRect = {0, 0, 0, 0};
    reg.emplace_component<component::Drawable>(staticObject, staticDrawable);
    
    auto movingObject = reg.spawn_entity();
    reg.emplace_component<component::transform>(movingObject, component::transform{50.0f, 50.0f, 0.0f, 1.0f, 1.0f});
    
    component::Drawable movingDrawable;
    movingDrawable.texturePath = "enemy.png";
    movingDrawable.tint = {255, 255, 255, 255};
    movingDrawable.visible = true;
    movingDrawable.layer = 1;
    movingDrawable.hasTextureRect = false;
    movingDrawable.textureRect = {0, 0, 0, 0};
    reg.emplace_component<component::Drawable>(movingObject, movingDrawable);
    
    // Render system (processes all drawable entities)
    reg.add_system([](registry& r) {
        auto& transforms = r.get_components<component::transform>();
        auto& drawables = r.get_components<component::Drawable>();
        
        std::cout << "Rendering frame:" << std::endl;
        size_t minSize = std::min(transforms.size(), drawables.size());
        
        for (size_t i = 0; i < minSize; ++i) {
            if (transforms.has(i) && drawables.has(i)) {
                auto& t = transforms[i];
                auto& d = drawables[i];
                std::cout << "  Draw " << d.texturePath << " at (" << t._x << ", " << t._y << ") layer " << d.layer << std::endl;
            }
        }
    });
    
    // Movement system (only processes entities with both transform and some movement flag)
    // For this demo, we'll move entities on layer 1
    reg.add_system([](registry& r) {
        auto& transforms = r.get_components<component::transform>();
        auto& drawables = r.get_components<component::Drawable>();
        
        size_t minSize = std::min(transforms.size(), drawables.size());
        
        for (size_t i = 0; i < minSize; ++i) {
            if (transforms.has(i) && drawables.has(i)) {
                auto& t = transforms[i];
                auto& d = drawables[i];
                
                // Only move objects on layer 1 (moving entities)
                if (d.layer == 1) {
                    t._x += 2.0f;
                    std::cout << "  Moving entity " << i << " to x=" << t._x << std::endl;
                }
            }
        }
    });
    
    // Run simulation
    for (int frame = 0; frame < 3; ++frame) {
        std::cout << "\n--- Frame " << frame << " ---" << std::endl;
        reg.run_systems();
    }
    
    std::cout << "✅ ECS architecture demonstration complete!" << std::endl;
}

int main() {
    std::cout << "🧪 SIMPLIFIED PHYSICS SYSTEMS TEST" << std::endl;
    std::cout << "===================================" << std::endl;
    
    try {
        test_basic_registry();
        test_system_execution();
        simulate_simple_movement();
        test_entity_lifecycle();
        demonstrate_ecs_architecture();
        
        std::cout << "\n🎉 ALL SIMPLIFIED TESTS PASSED! 🎉" << std::endl;
        std::cout << "\nThis demonstrates that your ECS architecture is working correctly." << std::endl;
        std::cout << "To test the physics systems specifically, you'll need to add the physics" << std::endl;
        std::cout << "component instantiations to ComponentInstantiations.cpp" << std::endl;
        
        return 0;
        
    } catch (const std::exception& e) {
        std::cerr << "❌ ERROR: " << e.what() << std::endl;
        return 1;
    } catch (...) {
        std::cerr << "❌ UNKNOWN ERROR" << std::endl;
        return 1;
    }
}
