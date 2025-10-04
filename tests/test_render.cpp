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
#include "../GameEngine/Graphic/Systems/InputEnums.hpp"
#include "../GameEngine/Graphic/Systems/InputManager.hpp"

#include <dlfcn.h>
#include <iostream>

typedef graphics::IGraphicsBackend* (*CreateBackendFunc)();
typedef void (*DestroyBackendFunc)(graphics::IGraphicsBackend*);
typedef void (*SetBackendFunc)(graphics::IGraphicsBackend*);
typedef input::IInputBackend* (*GetInputBackendFunc)(graphics::IGraphicsBackend*);
typedef void (*SetInputBackendFunc)(input::IInputBackend*);

int main() {
    void* backendHandle = nullptr;
    void* renderHandle = nullptr;
    graphics::IGraphicsBackend* backend = nullptr;
    
    try {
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
        
        // Initialiser la fenêtre
        backend->init(800, 600, "R-Type Graphics Engine");
        std::cout << "Window initialized, isOpen = " << backend->isOpen() << std::endl;
        
        // 3. Récupérer l'input backend
        auto get_input_backend = (GetInputBackendFunc)dlsym(backendHandle, "get_input_backend");
        if (!get_input_backend) {
            throw std::runtime_error(std::string("Failed to find get_input_backend: ") + dlerror());
        }
        
        input::IInputBackend* inputBackend = get_input_backend(backend);
        if (!inputBackend) {
            throw std::runtime_error("Failed to get input backend");
        }
        std::cout << "Input backend retrieved" << std::endl;
        
        // 4. Configurer InputManager
        input::InputManager& inputMgr = input::InputManager::getInstance();
        inputMgr.setBackend(inputBackend);
        
        // ===== CONFIGURATION DES INPUTS (DANS LE JEU) =====
        inputMgr.createAction("MoveUp");
        inputMgr.createAction("MoveDown");
        inputMgr.createAction("MoveLeft");
        inputMgr.createAction("MoveRight");
        inputMgr.createAction("Shoot");
        inputMgr.createAction("Pause");
        
        // Mapper les touches (le dev du jeu décide)
        inputMgr.bindKey("MoveUp", input::Key::Z);
        inputMgr.bindKey("MoveUp", input::Key::Up);
        
        inputMgr.bindKey("MoveDown", input::Key::S);
        inputMgr.bindKey("MoveDown", input::Key::Down);
        
        inputMgr.bindKey("MoveLeft", input::Key::Q);
        inputMgr.bindKey("MoveLeft", input::Key::Left);
        
        inputMgr.bindKey("MoveRight", input::Key::D);
        inputMgr.bindKey("MoveRight", input::Key::Right);
        
        inputMgr.bindKey("Shoot", input::Key::Space);
        inputMgr.bindKey("Pause", input::Key::Escape);


        
        std::cout << "Input actions configured" << std::endl;
        
        // 5. Charger le render system
        renderHandle = dlopen("./LibEngine/Systems/render_system.so", RTLD_NOW);
        if (!renderHandle) {
            throw std::runtime_error(std::string("Failed to load render system: ") + dlerror());
        }
        std::cout << "Render system loaded" << std::endl;
        
        auto set_backend = (SetBackendFunc)dlsym(renderHandle, "set_graphics_backend");
        if (!set_backend) {
            throw std::runtime_error(std::string("Failed to find set_graphics_backend: ") + dlerror());
        }
        set_backend(backend);
        std::cout << "Backend set for render system" << std::endl;
        
        auto register_render = (void(*)(registry&))dlsym(renderHandle, "register_systems");
        if (!register_render) {
            throw std::runtime_error(std::string("Failed to find register_systems: ") + dlerror());
        }
        register_render(reg);
        std::cout << "Render system registered" << std::endl;
        
        // 6. Charger l'input system
        loader.loadPlugin("./LibEngine/Systems/input_system.so", reg);
        std::cout << "Input system registered" << std::endl;
        
        // 7. Créer les entités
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
        ctrl._speed = 10.0f;
        ctrl._enabled = true;
        reg.emplace_component<component::controllable>(player, ctrl);
        std::cout << "Controllable added" << std::endl;
        
        // 8. Game loop
        std::cout << "\n=== Game loop starting ===" << std::endl;
        
        while (backend->isOpen()) {
            reg.run_systems();  // Met à jour InputManager
            
            // LE JEU applique le comportement
            auto& transform = reg.get_components<component::transform>()[player];
            auto& controllable = reg.get_components<component::controllable>()[player];
            
            if (controllable._enabled) {
                if (inputMgr.isActionPressed("MoveUp")) {
                    transform._y -= controllable._speed;
                }
                if (inputMgr.isActionPressed("MoveDown")) {
                    transform._y += controllable._speed;
                }
                if (inputMgr.isActionPressed("MoveLeft")) {
                    transform._x -= controllable._speed;
                }
                if (inputMgr.isActionPressed("MoveRight")) {
                    transform._x += controllable._speed;
                }
                if (inputMgr.isActionPressed("Shoot")) {
                    transform._y -= 10.0f;
                }
            }
            
            if (inputMgr.isActionJustPressed("Pause")) {
                std::cout << "[Game] Pause pressed!" << std::endl;
            }
        }
        
        std::cout << "Game loop ended" << std::endl;
        
        // 9. Nettoyage
        if (backend) {
            auto destroy_backend = (DestroyBackendFunc)dlsym(backendHandle, "destroy_backend");
            if (destroy_backend) {
                destroy_backend(backend);
                std::cout << "Backend destroyed" << std::endl;
            }
            backend = nullptr;
        }
        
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
