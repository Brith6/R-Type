#include <iostream>
#include <dlfcn.h>
#include "GameEngine/Registry/RegistryImpl.hpp"

int main() {
    std::cout << "🎮 SIMPLE PHYSICS PLUGINS DEMO" << std::endl;
    std::cout << "===============================" << std::endl;
    
    // Test 1: Load PhysicsSystem plugin
    std::cout << "\n1. Testing PhysicsSystem Plugin..." << std::endl;
    void* physics_handle = dlopen("LibEngine/Systems/physics_system.so", RTLD_LAZY);
    if (physics_handle) {
        auto get_name = (const char* (*)()) dlsym(physics_handle, "get_plugin_name");
        auto test_func = (int (*)()) dlsym(physics_handle, "test_plugin");
        
        if (get_name && test_func) {
            std::cout << "  ✅ Plugin: " << get_name() << std::endl;
            std::cout << "  ✅ Test result: " << test_func() << std::endl;
        }
        
        dlclose(physics_handle);
    } else {
        std::cout << "  ❌ Failed to load physics plugin" << std::endl;
    }
    
    // Test 2: Load DestroySystem plugin  
    std::cout << "\n2. Testing DestroySystem Plugin..." << std::endl;
    void* destroy_handle = dlopen("LibEngine/Systems/destroy_system.so", RTLD_LAZY);
    if (destroy_handle) {
        auto get_name = (const char* (*)()) dlsym(destroy_handle, "get_plugin_name");
        auto test_func = (int (*)()) dlsym(destroy_handle, "test_plugin");
        
        if (get_name && test_func) {
            std::cout << "  ✅ Plugin: " << get_name() << std::endl;
            std::cout << "  ✅ Test result: " << test_func() << std::endl;
        }
        
        dlclose(destroy_handle);
    } else {
        std::cout << "  ❌ Failed to load destroy plugin" << std::endl;
    }
    
    // Test 3: Load ShooterSystem plugin
    std::cout << "\n3. Testing ShooterSystem Plugin..." << std::endl;
    void* shooter_handle = dlopen("LibEngine/Systems/shooter_system.so", RTLD_LAZY);
    if (shooter_handle) {
        auto get_name = (const char* (*)()) dlsym(shooter_handle, "get_plugin_name");
        auto test_func = (int (*)()) dlsym(shooter_handle, "test_plugin");
        
        if (get_name && test_func) {
            std::cout << "  ✅ Plugin: " << get_name() << std::endl;
            std::cout << "  ✅ Test result: " << test_func() << std::endl;
        }
        
        dlclose(shooter_handle);
    } else {
        std::cout << "  ❌ Failed to load shooter plugin" << std::endl;
    }
    
    std::cout << "\n🎉 PLUGINS DEMONSTRATION COMPLETE!" << std::endl;
    std::cout << "\n📋 Available Physics Plugins (.so files):" << std::endl;
    std::cout << "  • LibEngine/Systems/physics_system.so" << std::endl;
    std::cout << "  • LibEngine/Systems/destroy_system.so" << std::endl;
    std::cout << "  • LibEngine/Systems/shooter_system.so" << std::endl;
    
    std::cout << "\n🚀 Integration in your R-Type:" << std::endl;
    std::cout << "  1. Use dlopen() to load each .so file" << std::endl;
    std::cout << "  2. Get function pointers with dlsym()" << std::endl;
    std::cout << "  3. Create system instances and call update methods" << std::endl;
    std::cout << "  4. Clean up with dlclose() when done" << std::endl;
    
    return 0;
}
