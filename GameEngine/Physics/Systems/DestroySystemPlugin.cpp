#include "../Components/Physics.hpp"
#include "../Components/Movement.hpp"
#include "../Components/Enemy.hpp"
//#include "../../Registry/RegistryImpl.hpp"
#include "../../Registry/Registry.hpp"

// Namespace pour éviter les conflits
namespace plugin_destroy {

class PluginDestroySystem {
public:
    void call_system(registry &r, float deltaTime) {
        (void)deltaTime; // Avoid unused parameter warning
        
        // Simplified destroy logic for plugin
        auto &positions = r.get_components<PositionComponent>();
        auto &lives = r.get_components<LifeComponent>();
        
        for (size_t i = 0; i < positions.size() && i < lives.size(); i++) {
            if (positions.has(i) && lives.has(i)) {
                auto &life = lives[i];
                if (life.getLives() <= 0) {
                    r.kill_entity(i);
                }
            }
        }
    }
};

} // namespace plugin_destroy

// Interface C pour le plugin
extern "C" {
    void* create_destroy_system() {
        return new plugin_destroy::PluginDestroySystem();
    }
    
    void destroy_destroy_system(void* system) {
        delete static_cast<plugin_destroy::PluginDestroySystem*>(system);
    }
    
    void destroy_system_update(void* system, void* registry_ptr, float deltaTime) {
        auto* destroy_sys = static_cast<plugin_destroy::PluginDestroySystem*>(system);
        auto* reg = static_cast<registry*>(registry_ptr);
        destroy_sys->call_system(*reg, deltaTime);
    }
    
    const char* get_plugin_name() {
        return "DestroySystem";
    }
    
    const char* get_plugin_version() {
        return "1.0.0";
    }
    
    int test_plugin() {
        return 2; // DestroySystem plugin ID
    }
}
