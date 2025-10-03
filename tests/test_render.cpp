// Inclure les implémentations AVANT tout
#include "../GameEngine/Registry/SparseArrayImpl.hpp"
#include "../GameEngine/Registry/RegistryImpl.hpp"
#include "../GameEngine/Registry/SystemLoader.hpp"

// Vos composants
#include "../GameEngine/Graphic/Components/hpp/Transform.hpp"
#include "../GameEngine/Graphic/Components/hpp/Drawable.hpp"
#include "../GameEngine/Graphic/Components/hpp/Controllable.hpp"
#include "../GameEngine/Graphic/Components/hpp/Camera.hpp"
#include "../GameEngine/Graphic/back_lib/IGraphicsBackend.hpp"

#include <dlfcn.h>
#include <iostream>

typedef graphics::IGraphicsBackend* (*CreateBackendFunc)();
typedef void (*DestroyBackendFunc)(graphics::IGraphicsBackend*);
typedef void (*SetBackendFunc)(graphics::IGraphicsBackend*);

int main() {
    void* backendHandle = nullptr;
    void* renderHandle = nullptr;
    graphics::IGraphicsBackend* backend = nullptr;
    
    try {
        // IMPORTANT: SystemLoader DOIT vivre plus longtemps que registry
        // car registry contient des std::function qui pointent vers le code des .so
        SystemLoader loader;
        registry reg;
        
        // Enregistrement des composants
        reg.register_components<component::transform>();
        reg.register_components<component::Drawable>();
        reg.register_components<component::controllable>();
        reg.register_components<component::Camera>();
        
        std::cout << "Components registered successfully" << std::endl;
        
        // 1. Charger le backend
        backendHandle = dlopen("./LibEngine/Backends/sfml_backend.so", RTLD_NOW);
        if (!backendHandle) {
            throw std::runtime_error(std::string("Failed to load backend: ") + dlerror());
        }
        std::cout << "Backend loaded" << std::endl;
        
        // 2. Créer l'instance du backend
        auto create_backend = (CreateBackendFunc)dlsym(backendHandle, "create_backend");
        if (!create_backend) {
            throw std::runtime_error(std::string("Failed to find create_backend: ") + dlerror());
        }
        
        backend = create_backend();
        if (!backend) {
            throw std::runtime_error("Failed to create backend instance");
        }
        std::cout << "Backend instance created" << std::endl;
        
        // 3. Charger le render system
        renderHandle = dlopen("./LibEngine/Systems/render_system.so", RTLD_NOW);
        if (!renderHandle) {
            throw std::runtime_error(std::string("Failed to load render system: ") + dlerror());
        }
        std::cout << "Render system loaded" << std::endl;
        
        // 4. Injecter le backend dans le render system
        auto set_backend = (SetBackendFunc)dlsym(renderHandle, "set_graphics_backend");
        if (!set_backend) {
            throw std::runtime_error(std::string("Failed to find set_graphics_backend: ") + dlerror());
        }
        
        set_backend(backend);
        std::cout << "Backend set for render system" << std::endl;
        
        // IMPORTANT: Initialiser la fenêtre AVANT la game loop
        backend->init(800, 600, "R-Type Graphics Engine");
        std::cout << "Window initialized, isOpen = " << backend->isOpen() << std::endl;
        
        // 5. Enregistrer les systèmes
        auto register_render = (void(*)(registry&))dlsym(renderHandle, "register_systems");
        if (!register_render) {
            throw std::runtime_error(std::string("Failed to find register_systems: ") + dlerror());
        }
        register_render(reg);
        std::cout << "Render system registered" << std::endl;
        
        loader.loadPlugin("./LibEngine/Systems/input_system.so", reg);
        std::cout << "Input system registered" << std::endl;
        
        // 6. Créer les entités
        auto player = reg.spawn_entity();
        std::cout << "Player entity created: " << player << std::endl;
        
        reg.emplace_component<component::transform>(player, 400.0f, 300.0f, 0.0f, 1.0f, 1.0f);
        std::cout << "Transform added" << std::endl;
        
        component::Drawable drawable;
        drawable.texturePath = "assets/player.gif";
        drawable.tint = {255, 255, 255, 255};
        drawable.visible = true;
        drawable.layer = 1;
        drawable.hasTextureRect = false;
        reg.emplace_component<component::Drawable>(player, drawable);
        std::cout << "Drawable added" << std::endl;
        
        component::controllable ctrl;
        ctrl._speed = 3.0f;
        ctrl._enabled = true;
        reg.emplace_component<component::controllable>(player, ctrl);
        std::cout << "Controllable added" << std::endl;
        
        // 7. Game loop
        std::cout << "\n=== Game loop starting ===" << std::endl;
        
        while (backend->isOpen()) {
            reg.run_systems();
        }
        
        std::cout << "Game loop ended" << std::endl;
        
        // 8. Nettoyage dans l'ordre CRITIQUE
        // IMPORTANT: Détruire le backend AVANT que registry et loader ne soient détruits
        if (backend) {
            auto destroy_backend = (DestroyBackendFunc)dlsym(backendHandle, "destroy_backend");
            if (destroy_backend) {
                destroy_backend(backend);
                std::cout << "Backend destroyed" << std::endl;
            }
            backend = nullptr;
        }
        
        // À ce point, reg et loader vont être détruits automatiquement
        // dans l'ordre inverse de leur création:
        // 1. reg sera détruit (les std::function pointent encore vers les .so)
        // 2. loader sera détruit (ferme les .so)
        // C'est l'ordre correct !
        
    } catch (const std::exception& e) {
        std::cerr << "ERROR: " << e.what() << std::endl;
        
        if (backend && backendHandle) {
            auto destroy_backend = (DestroyBackendFunc)dlsym(backendHandle, "destroy_backend");
            if (destroy_backend) {
                destroy_backend(backend);
            }
        }
        
        if (renderHandle) dlclose(renderHandle);
        if (backendHandle) dlclose(backendHandle);
        
        return 1;
    }
    
    // 9. Fermer les handles manuels (render et backend)
    if (renderHandle) {
        dlclose(renderHandle);
        std::cout << "Render handle closed" << std::endl;
    }
    if (backendHandle) {
        dlclose(backendHandle);
        std::cout << "Backend handle closed" << std::endl;
    }
    
    std::cout << "\n=== Program ended successfully ===" << std::endl;
    
    return 0;
}
