#include "../Components/Physics.hpp"
#include "../Components/Movement.hpp"
#include "../Components/Enemy.hpp"
#include "../Components/Shooter.hpp"
#include "../Components/Collider.hpp"
//#include "../../Registry/RegistryImpl.hpp"
#include "../../Registry/Registry.hpp"

// Include PhysicsSystem class
#include "PhysicsSystem.hpp"

// Interface C pour PhysicsSystem uniquement
extern "C" {
    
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

const char* get_plugin_name() {
    return "PhysicsSystem";
}

const char* get_plugin_version() {
    return "1.0.0";
}

int test_plugin() {
    return 1; // PhysicsSystem plugin ID
}

} // extern "C"
