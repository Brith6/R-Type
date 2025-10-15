#include <iostream>
#include <dlfcn.h>
#include <vector>
#include <string>
#include "GameEngine/Registry/RegistryImpl.hpp"

class PhysicsPluginManager {
private:
    struct PluginHandle {
        std::string name;
        void* handle;
        void* system;
        
        // Function pointers pour chaque système
        void* (*create_func)(void*);
        void (*destroy_func)(void*);
        void (*update_func)(void*, void*, float);
    };
    
    std::vector<PluginHandle> plugins;
    
public:
    bool loadPhysicsPlugin(const std::string& path, const std::string& name, registry* reg = nullptr) {
        std::cout << "🔧 Loading " << name << " plugin..." << std::endl;
        
        void* handle = dlopen(path.c_str(), RTLD_LAZY);
        if (!handle) {
            std::cerr << "❌ Failed to load " << name << ": " << dlerror() << std::endl;
            return false;
        }
        
        PluginHandle plugin;
        plugin.name = name;
        plugin.handle = handle;
        
        // Load function pointers based on plugin type
        if (name == "PhysicsSystem") {
            auto create_physics = (void* (*)()) dlsym(handle, "create_physics_system");
            plugin.destroy_func = (void (*)(void*)) dlsym(handle, "destroy_physics_system");
            plugin.update_func = (void (*)(void*, void*, float)) dlsym(handle, "physics_system_update");
            
            if (create_physics) {
                plugin.system = create_physics();
                plugin.create_func = nullptr; // Different signature
            }
        }
        else if (name == "DestroySystem") {
            auto create_destroy = (void* (*)()) dlsym(handle, "create_destroy_system");
            plugin.destroy_func = (void (*)(void*)) dlsym(handle, "destroy_destroy_system");
            plugin.update_func = (void (*)(void*, void*, float)) dlsym(handle, "destroy_system_update");
            
            if (create_destroy) {
                plugin.system = create_destroy();
                plugin.create_func = nullptr; // Different signature
            }
        }
        else if (name == "ShootSystem") {
            plugin.create_func = (void* (*)(void*)) dlsym(handle, "create_shoot_system");
            plugin.destroy_func = (void (*)(void*)) dlsym(handle, "destroy_shoot_system");
            // ShootSystem has different signature
            plugin.update_func = nullptr;
            
            if (plugin.create_func && reg) {
                plugin.system = plugin.create_func(reg);
            }
        }
        
        if (!plugin.destroy_func) {
            std::cerr << "❌ Missing required functions in " << name << std::endl;
            dlclose(handle);
            return false;
        }
        
        plugins.push_back(plugin);
        std::cout << "✅ " << name << " loaded successfully!" << std::endl;
        return true;
    }
    
    void updatePhysics(registry& reg, float deltaTime) {
        for (auto& plugin : plugins) {
            if (plugin.update_func && plugin.system) {
                plugin.update_func(plugin.system, &reg, deltaTime);
            }
        }
    }
    
    void cleanup() {
        for (auto& plugin : plugins) {
            if (plugin.destroy_func && plugin.system) {
                plugin.destroy_func(plugin.system);
            }
            if (plugin.handle) {
                dlclose(plugin.handle);
            }
        }
        plugins.clear();
    }
    
    ~PhysicsPluginManager() {
        cleanup();
    }
};

int main() {
    std::cout << "🎮 R-TYPE PHYSICS PLUGINS USAGE EXAMPLE" << std::endl;
    std::cout << "=========================================" << std::endl;
    
    // Create ECS registry
    registry gameRegistry;
    
    // Create plugin manager
    PhysicsPluginManager pluginManager;
    
    // Load physics plugins
    std::cout << "\n1. Loading Physics Plugins..." << std::endl;
    pluginManager.loadPhysicsPlugin("LibEngine/Systems/physics_system.so", "PhysicsSystem", &gameRegistry);
    pluginManager.loadPhysicsPlugin("LibEngine/Systems/destroy_system.so", "DestroySystem");
    pluginManager.loadPhysicsPlugin("LibEngine/Systems/shooter_system.so", "ShootSystem", &gameRegistry);
    
    // Create some test entities
    std::cout << "\n2. Creating test entities..." << std::endl;
    auto player = gameRegistry.spawn_entity();
    auto enemy = gameRegistry.spawn_entity();
    
    std::cout << "  ✅ Player entity: " << player << std::endl;
    std::cout << "  ✅ Enemy entity: " << enemy << std::endl;
    
    // Simulate game loop
    std::cout << "\n3. Running physics simulation..." << std::endl;
    float deltaTime = 0.016f; // 60 FPS
    
    for (int frame = 0; frame < 5; ++frame) {
        std::cout << "  Frame " << frame << ": Updating physics..." << std::endl;
        pluginManager.updatePhysics(gameRegistry, deltaTime);
    }
    
    std::cout << "\n🎉 PHYSICS PLUGINS DEMONSTRATION COMPLETE!" << std::endl;
    std::cout << "\n📋 Your R-Type game can now use:" << std::endl;
    std::cout << "  • LibEngine/Systems/physics_system.so - Movement & gravity" << std::endl;
    std::cout << "  • LibEngine/Systems/destroy_system.so - Entity lifecycle" << std::endl;
    std::cout << "  • LibEngine/Systems/shooter_system.so - Projectile creation" << std::endl;
    
    // Cleanup is automatic via destructor
    return 0;
}
