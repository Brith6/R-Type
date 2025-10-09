// Inclure les implémentations AVANT tout
#include "../GameEngine/Registry/SparseArrayImpl.hpp"
#include "../GameEngine/Registry/RegistryImpl.hpp"
#include "../GameEngine/Registry/SystemLoader.hpp"

// Composants
#include "../GameEngine/Graphic/Components/hpp/Transform.hpp"
#include "../GameEngine/Graphic/Components/hpp/Drawable.hpp"
#include "../GameEngine/Graphic/Components/hpp/Controllable.hpp"
#include "../GameEngine/Graphic/Components/hpp/Camera.hpp"
#include "../GameEngine/Graphic/back_lib/IGraphicsBackend.hpp"
#include "../GameEngine/Graphic/Systems/InputEnums.hpp"
#include "../GameEngine/Graphic/Systems/InputManager.hpp"

#include <dlfcn.h>
#include <iostream>
#include <chrono>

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
        
        // --- Enregistrement des composants ---
        reg.register_components<component::transform>();
        reg.register_components<component::Drawable>();
        reg.register_components<component::controllable>();
        reg.register_components<component::Camera>();
        std::cout << "Components registered successfully" << std::endl;
        
        // --- Charger le backend graphique ---
        backendHandle = dlopen("./LibEngine/Backends/sfml_backend.so", RTLD_NOW | RTLD_GLOBAL);
        if (!backendHandle)
            throw std::runtime_error(std::string("Failed to load backend: ") + dlerror());
        std::cout << "Backend loaded" << std::endl;

        auto create_backend = (CreateBackendFunc)dlsym(backendHandle, "create_backend");
        if (!create_backend)
            throw std::runtime_error(std::string("Failed to find create_backend: ") + dlerror());

        backend = create_backend();
        if (!backend)
            throw std::runtime_error("Failed to create backend instance");

        backend->init(800, 600, "R-Type Graphics Engine");
        std::cout << "Window initialized, isOpen = " << backend->isOpen() << std::endl;

        // --- Input backend ---
        auto get_input_backend = (GetInputBackendFunc)dlsym(backendHandle, "get_input_backend");
        if (!get_input_backend)
            throw std::runtime_error(std::string("Failed to find get_input_backend: ") + dlerror());

        input::IInputBackend* inputBackend = get_input_backend(backend);
        if (!inputBackend)
            throw std::runtime_error("Failed to get input backend");

        input::InputManager& inputMgr = input::InputManager::getInstance();
        inputMgr.setBackend(inputBackend);

        // --- Config inputs ---
        inputMgr.createAction("MoveUp");
        inputMgr.createAction("MoveDown");
        inputMgr.createAction("MoveLeft");
        inputMgr.createAction("MoveRight");
        inputMgr.createAction("Shoot");
        inputMgr.createAction("Pause");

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
        inputMgr.bindMouseButton("MoveUp", input::MouseButton::Left);
        inputMgr.bindMouseButton("MoveDown", input::MouseButton::Right);
        inputMgr.bindMouseButton("MoveLeft", input::MouseButton::XButton1);
        inputMgr.bindMouseButton("MoveRight", input::MouseButton::XButton2);
        std::cout << "Input actions configured" << std::endl;

        // --- Charger le render system ---
        renderHandle = dlopen("./LibEngine/Systems/render_system.so", RTLD_NOW);
        if (!renderHandle)
            throw std::runtime_error(std::string("Failed to load render system: ") + dlerror());
        std::cout << "Render system loaded" << std::endl;

        auto set_backend = (SetBackendFunc)dlsym(renderHandle, "set_graphics_backend");
        if (!set_backend)
            throw std::runtime_error(std::string("Failed to find set_graphics_backend: ") + dlerror());
        set_backend(backend);

        auto register_render = (void(*)(registry&))dlsym(renderHandle, "register_systems");
        if (!register_render)
            throw std::runtime_error(std::string("Failed to find register_systems: ") + dlerror());
        register_render(reg);
        std::cout << "Render system registered" << std::endl;

        // --- Charger input system ---
        loader.loadPlugin("./LibEngine/Systems/input_system.so", reg);
        std::cout << "Input system registered" << std::endl;

        // --- Créer entité joueur ---
        auto player = reg.spawn_entity();
        reg.emplace_component<component::transform>(player, 400.f, 300.f, 0.f, 2.f, 2.f);

        component::Drawable drawable;
        drawable.texturePath = "assets/player.gif";
        drawable.tint = {255, 255, 255, 255};
        drawable.visible = true;
        drawable.layer = 1;
        drawable.isAnimated = true;

        // --- Paramètres animation ---
        int frameWidth = 17;
        int frameHeight = 20;
        int frameCount = 12;
        drawable.animation.frameDuration = 0.085f;
        drawable.animation.loop = true;
        for (int i = 0; i < frameCount; ++i) {
            drawable.animation.frames.push_back({i * frameWidth, 0, frameWidth, frameHeight});
        }
        drawable.currentFrame = 0;
        drawable.frameTimer = 0.f;
        drawable.textureRect = drawable.animation.frames[0];
        drawable.hasTextureRect = true;
        drawable.originX = 0.f;
        drawable.originY = 0.f;
        drawable.flipHorizontal = false;
        drawable.flipVertical = false;

        reg.emplace_component<component::Drawable>(player, drawable);

        component::controllable ctrl;
        ctrl._speed = 5.f;
        ctrl._enabled = true;
        reg.emplace_component<component::controllable>(player, ctrl);

        // --- Game loop ---
        std::cout << "\n=== Game loop starting ===" << std::endl;
        using clock = std::chrono::high_resolution_clock;
        auto lastTime = clock::now();

        while (backend->isOpen()) {
            auto currentTime = clock::now();
            std::chrono::duration<float> elapsed = currentTime - lastTime;
            float deltaTime = elapsed.count();
            lastTime = currentTime;

            reg.run_systems();  // Input + Render

            // --- Animation ---
            auto& drawables = reg.get_components<component::Drawable>();
            for (size_t i = 0; i < drawables.size(); ++i) {
                auto* d = drawables.get_ptr(i);
                if (!d || !d->isAnimated) continue;

                d->frameTimer += deltaTime;
                if (d->frameTimer >= d->animation.frameDuration) {
                    d->frameTimer = 0.f;
                    d->currentFrame++;
                    if (d->currentFrame >= d->animation.frames.size()) {
                        d->currentFrame = d->animation.loop ? 0 : d->animation.frames.size() - 1;
                    }
                    d->textureRect = d->animation.frames[d->currentFrame];
                }
            }

            // --- Mouvement joueur ---
            auto* transform = reg.get_components<component::transform>().get_ptr(player);
            auto* controllable = reg.get_components<component::controllable>().get_ptr(player);

            if (transform && controllable && controllable->_enabled) {
                if (inputMgr.isActionPressed("MoveUp")) transform->_y -= controllable->_speed;
                if (inputMgr.isActionPressed("MoveDown")) transform->_y += controllable->_speed;
                if (inputMgr.isActionPressed("MoveLeft")) transform->_x -= controllable->_speed;
                if (inputMgr.isActionPressed("MoveRight")) transform->_x += controllable->_speed;
                if (inputMgr.isActionJustPressed("Shoot")) std::cout << "[Game] Shoot!" << std::endl;
            }
            if (inputMgr.isActionJustPressed("Pause")) std::cout << "[Game] Pause pressed!" << std::endl;
        }

        std::cout << "Game loop ended" << std::endl;

        // --- Nettoyage backend ---
        if (backend) {
            auto destroy_backend = (DestroyBackendFunc)dlsym(backendHandle, "destroy_backend");
            if (destroy_backend) destroy_backend(backend);
            backend = nullptr;
        }

    } catch (const std::exception& e) {
        std::cerr << "ERROR: " << e.what() << std::endl;
    }

    if (renderHandle) dlclose(renderHandle);
    if (backendHandle) dlclose(backendHandle);

    std::cout << "\n=== Program ended successfully ===" << std::endl;
    return 0;
}
