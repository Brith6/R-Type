#include "PhysicsSystem.hpp"
//#include "../../Registry/RegistryImpl.hpp"
#include "../../Registry/Registry.hpp"
#include "../Components/Physics.hpp"
#include "../Components/Movement.hpp"
#include "../Components/Enemy.hpp"
#include "../Components/Shooter.hpp"
#include "../Components/Collider.hpp"
#include <vector>
#include <any>

// Interface C unifiée pour tous les systèmes physiques
extern "C" {
    
// PhysicsSystem interface
void* create_physics_system() {
    return new PhysicsSystem();
}

void destroy_physics_system(void* system) {
    delete static_cast<PhysicsSystem*>(system);
}

void physics_system_update(void* system, void* registry_ptr, float deltaTime) {
    auto* phys_sys = static_cast<PhysicsSystem*>(system);
    auto* reg = static_cast<registry*>(registry_ptr);
    phys_sys->update(*reg, deltaTime);
}

// Plugin information
const char* get_plugin_name() {
    return "R-Type Physics Systems Plugin";
}

const char* get_plugin_version() {
    return "1.0.0";
}

const char* get_supported_systems() {
    return "PhysicsSystem";
}

// Helper function to check if plugin is loaded correctly
int test_plugin() {
    PhysicsSystem test_system;
    return 42; // Magic number to verify plugin loading
}

} // extern "C"
