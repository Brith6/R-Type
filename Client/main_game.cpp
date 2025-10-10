#include "../GameEngine/Registry/Registry.hpp"
#include "../GameEngine/Registry/SystemLoader.hpp"
#include "../GameEngine/Graphic/Components/hpp/Transform.hpp"
#include "../GameEngine/Graphic/Components/hpp/Drawable.hpp"
#include "../GameEngine/Graphic/Components/hpp/Text.hpp"
#include "../GameEngine/Graphic/Components/hpp/Camera.hpp"
#include "../GameEngine/Graphic/back_lib/IGraphicsBackend.hpp"
#include "../GameEngine/Graphic/Systems/InputEnums.hpp"
#include "../GameEngine/Graphic/Systems/InputManager.hpp"
#include "../GameEngine/Physics/Components/Movement.hpp"
#include "../GameEngine/Physics/Components/Physics.hpp"
#include "../GameEngine/Physics/Components/Collider.hpp"
#include "../RType-Game/Components/Player.hpp"
#include "../RType-Game/Components/Enemy.hpp"
#include "../RType-Game/Components/Projectile.hpp"
#include "../RType-Game/Components/Tag.hpp"
#include "../RType-Game/States/GameStateManager.hpp"
#include "../RType-Game/States/MenuState.hpp"
#include "../RType-Game/States/PlayingState.hpp"

#include <dlfcn.h>
#include <iostream>
#include <chrono>
#include <memory>

typedef graphics::IGraphicsBackend* (*CreateBackendFunc)();
typedef void (*DestroyBackendFunc)(graphics::IGraphicsBackend*);
typedef input::IInputBackend* (*GetInputBackendFunc)(graphics::IGraphicsBackend*);

int main() {
    void* backendHandle = nullptr;
    void* renderHandle = nullptr;
    graphics::IGraphicsBackend* backend = nullptr;
    
    try {
        SystemLoader loader;
        registry reg;
        
        std::cout << "=== R-Type Game Initialization ===" << std::endl;
        
        
        reg.register_components<component::transform>();
        reg.register_components<component::Drawable>();
        reg.register_components<component::Text>();
        reg.register_components<component::Camera>();
        reg.register_components<PositionComponent>();
        reg.register_components<VelocityComponent>();
        reg.register_components<AccelerationComponent>();
        reg.register_components<GravityComponent>();
        reg.register_components<RigidbodyComponent>();
        reg.register_components<BoundaryComponent>();
        reg.register_components<ColliderComponent>();
        reg.register_components<HealthComponent>();
        reg.register_components<DamageComponent>();
        reg.register_components<game::PlayerComponent>();
        reg.register_components<game::EnemyComponent>();
        reg.register_components<game::MovementPatternComponent>();
        reg.register_components<game::ProjectileComponent>();
        reg.register_components<game::PlayerTag>();
        reg.register_components<game::EnemyTag>();
        reg.register_components<game::ProjectileTag>();
        reg.register_components<game::PowerUpTag>();
        reg.register_components<game::ObstacleTag>();
        std::cout << "✓ Components registered" << std::endl;
        
        
        backendHandle = dlopen("./LibEngine/Backends/sfml_backend.so", RTLD_NOW | RTLD_GLOBAL);
        if (!backendHandle)
            throw std::runtime_error(std::string("Backend load failed: ") + dlerror());
        
        auto create_backend = (CreateBackendFunc)dlsym(backendHandle, "create_backend");
        if (!create_backend)
            throw std::runtime_error("create_backend not found");
        
        backend = create_backend();
        if (!backend)
            throw std::runtime_error("Backend creation failed");
        
        backend->init(1200, 800, "R-Type Game");
        std::cout << "✓ Window created (1200x800)" << std::endl;
        
        
        auto get_input_backend = (GetInputBackendFunc)dlsym(backendHandle, "get_input_backend");
        if (!get_input_backend)
            throw std::runtime_error("get_input_backend not found");
        
        input::IInputBackend* inputBackend = get_input_backend(backend);
        if (!inputBackend)
            throw std::runtime_error("Input backend failed");
        
        input::InputManager& inputMgr = input::InputManager::getInstance();
        inputMgr.setBackend(inputBackend);
        
        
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
        std::cout << "✓ Input configured" << std::endl;
        
        
        renderHandle = dlopen("./LibEngine/Systems/render_system.so", RTLD_NOW);
        if (!renderHandle)
            throw std::runtime_error(std::string("Render system load failed: ") + dlerror());
        
        auto set_backend = (void(*)(graphics::IGraphicsBackend*))dlsym(renderHandle, "set_graphics_backend");
        if (!set_backend)
            throw std::runtime_error("set_graphics_backend not found");
        set_backend(backend);
        
        auto register_render = (void(*)(registry&))dlsym(renderHandle, "register_systems");
        if (!register_render)
            throw std::runtime_error("register_systems not found");
        register_render(reg);
        std::cout << "✓ Render system loaded" << std::endl;
        
        
        loader.loadPlugin("./LibEngine/Systems/input_system.so", reg);
        std::cout << "✓ Input system loaded" << std::endl;
        
        
        GameStateManager stateManager;
        
        
        stateManager.pushState(std::make_unique<MenuState>(reg, backend));
        std::cout << "\n=== Game Loop Starting ===" << std::endl;
        std::cout << "Controls:" << std::endl;
        std::cout << "  Menu: Z/S or ↑/↓ to navigate, Space to select" << std::endl;
        std::cout << "  Game: Z/Q/S/D or arrows to move, Space to shoot, Escape to menu" << std::endl;
        std::cout << std::endl;
        
        
        using clock = std::chrono::high_resolution_clock;
        auto lastTime = clock::now();
        
        while (backend->isOpen() && stateManager.isRunning()) {
            auto currentTime = clock::now();
            std::chrono::duration<float> elapsed = currentTime - lastTime;
            float deltaTime = elapsed.count();
            lastTime = currentTime;
            
            if (deltaTime > 0.1f) deltaTime = 0.1f;
            
            
            GameState previousState = stateManager.getCurrentState();
            
            
            stateManager.update(deltaTime);
            
            
            GameState newState = stateManager.getCurrentState();
            
            if (newState != previousState && newState != GameState::QUIT) {
                std::cout << "\n========================================" << std::endl;
                std::cout << "[MAIN] State transition detected!" << std::endl;
                std::cout << "  From: " << (int)previousState << std::endl;
                std::cout << "  To: " << (int)newState << std::endl;
                std::cout << "========================================\n" << std::endl;
                
                
                if (newState == GameState::PLAYING) {
                    std::cout << "[MAIN] >>> Creating PlayingState <<<" << std::endl;
                    stateManager.changeState(std::make_unique<PlayingState>(reg, backend));
                }
                else if (newState == GameState::MENU) {
                    std::cout << "[MAIN] >>> Creating MenuState <<<" << std::endl;
                    stateManager.changeState(std::make_unique<MenuState>(reg, backend));
                }
            }
            
            
            reg.run_systems();
            stateManager.render();
        }
        
        std::cout << "\n=== Game Ending ===" << std::endl;
        
        
        if (backend) {
            auto destroy_backend = (DestroyBackendFunc)dlsym(backendHandle, "destroy_backend");
            if (destroy_backend) destroy_backend(backend);
            backend = nullptr;
        }
        
    } catch (const std::exception& e) {
        std::cerr << "ERROR: " << e.what() << std::endl;
        return 1;
    }
    
    if (renderHandle) dlclose(renderHandle);
    if (backendHandle) dlclose(backendHandle);
    
    std::cout << "✓ Program ended successfully" << std::endl;
    return 0;
}
