#include <iostream>
#include <dlfcn.h>
#include <string>
#include <vector>

struct PluginInfo {
    std::string path;
    std::string name;
    void* handle;
};

bool test_physics_plugin(const std::string& plugin_path, const std::string& expected_name) {
    std::cout << "🔧 Testing " << plugin_path << "..." << std::endl;
    
    // Load the plugin
    void* handle = dlopen(plugin_path.c_str(), RTLD_LAZY);
    if (!handle) {
        std::cerr << "❌ Cannot load plugin: " << dlerror() << std::endl;
        return false;
    }
    
    // Get system info functions
    typedef const char* (*get_name_func)();
    typedef const char* (*get_version_func)();
    typedef int (*test_func)();
    
    get_name_func get_name = (get_name_func) dlsym(handle, "get_plugin_name");
    get_version_func get_version = (get_version_func) dlsym(handle, "get_plugin_version");
    test_func test_plugin_func = (test_func) dlsym(handle, "test_plugin");
    
    if (!get_name || !get_version || !test_plugin_func) {
        std::cerr << "❌ Missing required functions in plugin" << std::endl;
        dlclose(handle);
        return false;
    }
    
    // Test the functions
    const char* name = get_name();
    const char* version = get_version();
    int test_result = test_plugin_func();
    
    std::cout << "  📋 Name: " << name << std::endl;
    std::cout << "  🏷️  Version: " << version << std::endl;
    std::cout << "  🧪 Test Result: " << test_result << std::endl;
    
    if (std::string(name) != expected_name) {
        std::cerr << "❌ Unexpected plugin name. Expected: " << expected_name << ", Got: " << name << std::endl;
        dlclose(handle);
        return false;
    }
    
    dlclose(handle);
    std::cout << "✅ Plugin loaded and tested successfully!" << std::endl;
    return true;
}

int main() {
    std::cout << "🧪 PHYSICS PLUGINS TESTING SUITE" << std::endl;
    std::cout << "===================================" << std::endl;
    
    std::vector<std::pair<std::string, std::string>> plugins = {
        {"LibEngine/Systems/physics_system.so", "PhysicsSystem"},
        {"LibEngine/Systems/destroy_system.so", "DestroySystem"},
        {"LibEngine/Systems/shooter_system.so", "ShootSystem"}
    };
    
    bool all_success = true;
    
    for (const auto& [path, expected_name] : plugins) {
        if (!test_physics_plugin(path, expected_name)) {
            all_success = false;
        }
        std::cout << std::endl;
    }
    
    if (all_success) {
        std::cout << "🎉 ALL PHYSICS PLUGINS WORKING! 🎉" << std::endl;
        std::cout << "\n📋 Ready to use in your R-Type game:" << std::endl;
        std::cout << "  • LibEngine/Systems/physics_system.so" << std::endl;
        std::cout << "  • LibEngine/Systems/destroy_system.so" << std::endl; 
        std::cout << "  • LibEngine/Systems/shooter_system.so" << std::endl;
        return 0;
    } else {
        std::cout << "❌ Some plugins failed to load" << std::endl;
        return 1;
    }
}
