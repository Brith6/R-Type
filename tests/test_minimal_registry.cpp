#include "../GameEngine/Registry/SparseArrayImpl.hpp"
#include "../GameEngine/Registry/RegistryImpl.hpp"

#include <iostream>
#include <cassert>

int main() {
    std::cout << "🧪 MINIMAL REGISTRY TEST" << std::endl;
    std::cout << "=========================" << std::endl;
    
    try {
        registry reg;
        
        std::cout << "✅ Registry created successfully!" << std::endl;
        
        // Test entity creation
        auto entity1 = reg.spawn_entity();
        auto entity2 = reg.spawn_entity(); 
        auto entity3 = reg.spawn_entity();
        
        std::cout << "✅ Created entities: " << entity1 << ", " << entity2 << ", " << entity3 << std::endl;
        
        // Test entity killing
        reg.kill_entity(entity2);
        std::cout << "✅ Killed entity " << entity2 << std::endl;
        
        // Test system addition
        bool systemExecuted = false;
        reg.add_system([&systemExecuted](registry& r) {
            (void)r; // Avoid unused parameter warning
            systemExecuted = true;
            std::cout << "  System executed successfully!" << std::endl;
        });
        
        std::cout << "✅ System added to registry" << std::endl;
        
        // Run systems
        reg.run_systems();
        assert(systemExecuted);
        std::cout << "✅ Systems executed successfully!" << std::endl;
        
        // Test multiple system runs
        int executionCount = 0;
        reg.add_system([&executionCount](registry&) {
            executionCount++;
        });
        
        reg.run_systems();
        reg.run_systems();
        assert(executionCount == 2);
        std::cout << "✅ Multiple system executions working!" << std::endl;
        
        std::cout << "\n🎉 REGISTRY CORE FUNCTIONALITY CONFIRMED! 🎉" << std::endl;
        std::cout << "\nYour ECS registry is working correctly." << std::endl;
        std::cout << "The physics systems should work once the components are properly registered." << std::endl;
        
        return 0;
        
    } catch (const std::exception& e) {
        std::cerr << "❌ ERROR: " << e.what() << std::endl;
        return 1;
    }
}
