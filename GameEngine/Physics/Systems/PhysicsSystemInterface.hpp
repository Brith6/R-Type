#ifndef PHYSICS_SYSTEM_INTERFACE_HPP_
#define PHYSICS_SYSTEM_INTERFACE_HPP_

extern "C" {
    // Interface C pour PhysicsSystem
    void* create_physics_system();
    void destroy_physics_system(void* system);
    void physics_system_update(void* system, void* registry, float deltaTime);
    
    // Interface C pour DestroySystem  
    void* create_destroy_system();
    void destroy_destroy_system(void* system);
    void destroy_system_update(void* system, void* registry, float deltaTime);
    
    // Interface C pour ShootSystem
    void* create_shoot_system(void* registry);
    void destroy_shoot_system(void* system);
    void shoot_system_update(void* system, void* params);
    
    // Fonctions d'information sur le système
    const char* get_physics_system_name();
    const char* get_physics_system_version();
}

#endif
