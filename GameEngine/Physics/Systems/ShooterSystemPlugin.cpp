#include "../Components/Physics.hpp"
#include "../Components/Movement.hpp"
//#include "../../Registry/RegistryImpl.hpp"
#include "../../Registry/Registry.hpp"
#include <vector>
#include <any>
#include <typeinfo>

// Versions plugin-spécifiques pour éviter les conflits
namespace plugin_shooter {

struct PluginInfo {
    std::type_info const& type;
    registry::entity_t entity;
    std::any component;
    
    template<typename T>
    PluginInfo(std::type_info const& t, registry::entity_t e, T&& comp) 
        : type(t), entity(e), component(std::forward<T>(comp)) {}
};

class PluginShootSystem {
private:
    registry& _registry;
    
public:
    PluginShootSystem(registry& reg) : _registry(reg) {}
    
    std::vector<std::vector<PluginInfo>> callSystem(std::vector<std::any> &params) {
        (void)params; // Avoid unused parameter warning
        
        std::vector<std::vector<PluginInfo>> infos;
        
        // Simplified shooter logic for plugin
        auto entity = _registry.spawn_entity();
        
        std::vector<PluginInfo> info = {
            PluginInfo(typeid(PositionComponent), entity, PositionComponent{100, 100}),
            PluginInfo(typeid(VelocityComponent), entity, VelocityComponent{5.0f, 0.0f})
        };
        infos.push_back(info);
        
        return infos;
    }
};

} // namespace plugin_shooter

// Interface C pour le plugin
extern "C" {
    void* create_shoot_system(void* registry_ptr) {
        auto* reg = static_cast<registry*>(registry_ptr);
        return new plugin_shooter::PluginShootSystem(*reg);
    }
    
    void destroy_shoot_system(void* system) {
        delete static_cast<plugin_shooter::PluginShootSystem*>(system);
    }
    
    void shoot_system_update(void* system, void* params) {
        auto* shoot_sys = static_cast<plugin_shooter::PluginShootSystem*>(system);
        auto* param_vec = static_cast<std::vector<std::any>*>(params);
        shoot_sys->callSystem(*param_vec);
    }
    
    const char* get_plugin_name() {
        return "ShootSystem";
    }
    
    const char* get_plugin_version() {
        return "1.0.0";
    }
    
    int test_plugin() {
        return 3; // ShootSystem plugin ID
    }
}
