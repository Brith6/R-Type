#include "PhysicsSystemInterface.hpp"
#include "PhysicsSystem.hpp"
//#include "../../Registry/RegistryImpl.hpp"
#include "../../Registry/Registry.hpp"
#include <vector>
#include <any>

// Include the implementation files for complete functionality
#include "DestroySystem.cpp"
#include "Shooter.cpp"

// Interface C pour PhysicsSystem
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

// Interface C pour DestroySystem
void* create_destroy_system() {
    return new DestroySystem();
}

void destroy_destroy_system(void* system) {
    delete static_cast<DestroySystem*>(system);
}

void destroy_system_update(void* system, void* registry_ptr, float deltaTime) {
    auto* destroy_sys = static_cast<DestroySystem*>(system);
    auto* reg = static_cast<registry*>(registry_ptr);
    destroy_sys->call_system(*reg, deltaTime);
}

// Interface C pour ShootSystem  
void* create_shoot_system(void* registry_ptr) {
    auto* reg = static_cast<registry*>(registry_ptr);
    return new ShootSystem(*reg);
}

void destroy_shoot_system(void* system) {
    delete static_cast<ShootSystem*>(system);
}

void shoot_system_update(void* system, void* params) {
    auto* shoot_sys = static_cast<ShootSystem*>(system);
    auto* param_vec = static_cast<std::vector<std::any>*>(params);
    shoot_sys->callSystem(*param_vec);
}

// Fonctions d'information
const char* get_physics_system_name() {
    return "R-Type Physics System";
}

const char* get_physics_system_version() {
    return "1.0.0";
}

} // extern "C"
