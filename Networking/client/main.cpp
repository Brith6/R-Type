#include "../../GameEngine/Registry/Registry.hpp"
#include "../../GameEngine/Registry/SystemLoader.hpp"
#include "../../GameEngine/Graphic/Components/hpp/Transform.hpp"
#include "../../GameEngine/Graphic/Components/hpp/Drawable.hpp"
#include "../../GameEngine/Graphic/Components/hpp/Text.hpp"
#include "../../GameEngine/Graphic/Components/hpp/Camera.hpp"
#include "../../GameEngine/Graphic/back_lib/IGraphicsBackend.hpp"
#include "../../GameEngine/Graphic/Systems/InputEnums.hpp"
#include "../../GameEngine/Graphic/Systems/InputManager.hpp"
#include "../../GameEngine/Physics/Components/Movement.hpp"
#include "../../GameEngine/Physics/Components/Physics.hpp"
#include "../../GameEngine/Physics/Components/Collider.hpp"
#include "../../RType-Game/Components/Player.hpp"
#include "../../RType-Game/Components/Enemy.hpp"
#include "../../RType-Game/Components/Projectile.hpp"
#include "../../RType-Game/Components/Tag.hpp"
#include "../../RType-Game/States/GameStateManager.hpp"
#include "../../RType-Game/States/MenuState.hpp"
#include "../../RType-Game/States/PlayingState.hpp"
// Networking lobby integration
#include "../../RType-Game/States/LobbyState.hpp"
#include "ClientHub.hpp"
#include "ClientRoom.hpp"
#include <boost/asio.hpp>

#include <dlfcn.h>
#include <iostream>
#include <chrono>
#include <memory>
#include <thread>

typedef graphics::IGraphicsBackend* (*CreateBackendFunc)();
typedef void (*DestroyBackendFunc)(graphics::IGraphicsBackend*);
typedef input::IInputBackend* (*GetInputBackendFunc)(graphics::IGraphicsBackend*);

int main(int argc, char** argv) {
    void* backendHandle = nullptr;
    void* renderHandle = nullptr;
    graphics::IGraphicsBackend* backend = nullptr;
    
    // Parse command line arguments for server connection
    std::string serverHost = "127.0.0.1";
    int serverPort = 4242;
    if (argc >= 3) {
        serverHost = argv[1];
        serverPort = std::stoi(argv[2]);
        if (serverPort < 0 || serverPort > 65535) {
            std::cerr << "Error: Invalid port " << serverPort << " (must be 0-65535)" << std::endl;
            return 1;
        }
    }
    std::cout << "Server configured: " << serverHost << ":" << serverPort << std::endl;
    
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
        std::cout << "  Menu: Z/S or ↑/↓ to navigate, Enter to select" << std::endl;
        std::cout << "  Game: Z/Q/S/D or arrows to move, Space or Left Click to shoot, Escape to menu" << std::endl;
        std::cout << std::endl;
        
        
        using clock = std::chrono::high_resolution_clock;
        auto lastTime = clock::now();
        
        // Store reference to lobby when created
        LobbyState* currentLobby = nullptr;
        static boost::asio::io_context hub_io; // static for lobby lifecycle
        
        while (backend->isOpen() && stateManager.isRunning()) {
            auto currentTime = clock::now();
            std::chrono::duration<float> elapsed = currentTime - lastTime;
            float deltaTime = elapsed.count();
            lastTime = currentTime;
            
            if (deltaTime > 0.1f) deltaTime = 0.1f;
            
            
            GameState previousState = stateManager.getCurrentState();
            
            
            stateManager.update(deltaTime);
            
            
            GameState newState = stateManager.getCurrentState();
            
            // PRIORITY 1: Check if LobbyState wants to launch the game
            if (currentLobby && stateManager.getCurrentState() == GameState::LOBBY) {
                if (currentLobby->shouldJoinRoom()) {
                    std::cout << "\n========================================" << std::endl;
                    std::cout << "[MAIN] >>> LOBBY → GAME TRANSITION <<<" << std::endl;
                    std::cout << "========================================\n" << std::endl;
                    
                    auto [roomId, roomPort] = currentLobby->getRoomToJoin();
                    std::cout << "[MAIN] Joining room " << roomId << " on port " << roomPort << std::endl;
                    
                    // Cleanup lobby state
                    currentLobby = nullptr;
                    
                    // Close the window as ClientRoom will create its own
                    std::cout << "[MAIN] Closing lobby window..." << std::endl;
                    backend->shutdown();
                    
                    // Now launch ClientRoom
                    std::cout << "[MAIN] Creating ClientRoom on port " << roomPort << "..." << std::endl;
                    
                    try {
                        // Create separate io_context for the game
                        std::cout << "[MAIN] Step 1: Creating io_context..." << std::endl;
                        boost::asio::io_context game_io;
                        auto guard = boost::asio::make_work_guard(game_io);
                        
                        std::cout << "[MAIN] Step 2: Creating ClientRoom (host=" << serverHost << ", port=" << roomPort << ")..." << std::endl;
                        // Create ClientRoom (this will create its own window)
                        ClientRoom clientRoom(game_io, serverHost, roomPort);
                        
                        std::cout << "[MAIN] Step 3: ClientRoom created successfully!" << std::endl;
                        
                        // *** SEND READY PACKET to server ***
                        std::cout << "[MAIN] Step 4: Sending READY to server - waiting for all players..." << std::endl;
                        clientRoom.sendReady();
                        
                        // Network thread
                        std::thread net_thread([&game_io]() {
                            game_io.run();
                        });
                        
                        // Launch game loop (blocks here)
                        clientRoom.run();
                        
                        game_io.stop();
                        if (net_thread.joinable())
                            net_thread.join();
                        
                        std::cout << "[MAIN] Game ended, exiting..." << std::endl;
                    } catch (const std::exception& e) {
                        std::cerr << "[MAIN] Error running game: " << e.what() << std::endl;
                    }
                    
                    // Exit main loop after game ends
                    return 0;
                }
            }
            
            // PRIORITY 2: Handle state transitions from menu
            if (newState != previousState && newState != GameState::QUIT) {
                std::cout << "\n========================================" << std::endl;
                std::cout << "[MAIN] State transition detected!" << std::endl;
                std::cout << "  From: " << (int)previousState << std::endl;
                std::cout << "  To: " << (int)newState << std::endl;
                std::cout << "========================================\n" << std::endl;
                
                // MENU → LOBBY transition
                if (newState == GameState::PLAYING && previousState == GameState::MENU) {
                    std::cout << "[MAIN] >>> MENU → LOBBY TRANSITION <<<" << std::endl;
                    
                    std::cout << "[MAIN] Step A: Creating ClientHub..." << std::endl;
                    // Create ClientHub (reuse static hub_io)
                    auto hub = std::make_shared<ClientHub>(hub_io);
                    std::cout << "[MAIN] Step B: ClientHub created" << std::endl;
                    
                    std::cout << "[MAIN] Step C: Connecting to hub " << serverHost << ":" << serverPort << "..." << std::endl;
                    
                    if (!hub->connect(serverHost, serverPort)) {
                        std::cerr << "[MAIN] Failed to connect to hub, returning to menu" << std::endl;
                        stateManager.changeState(std::make_unique<MenuState>(reg, backend));
                    } else {
                        std::cout << "[MAIN] Step D: Connected to hub, logging in..." << std::endl;
                        
                        // Login to server
                        hub->login("Player", "password");
                        
                        // Process login response (wait a bit)
                        for (int i = 0; i < 20; i++) {
                            hub->update();
                            hub_io.poll();
                            std::this_thread::sleep_for(std::chrono::milliseconds(50));
                        }
                        
                        std::cout << "[MAIN] Launching LobbyState..." << std::endl;
                        
                        // Change to LOBBY state
                        stateManager.setCurrentState(GameState::LOBBY);
                        auto lobbyState = std::make_unique<LobbyState>(hub, backend);
                        currentLobby = lobbyState.get(); // Store pointer before moving
                        stateManager.changeState(std::move(lobbyState));
                    }
                }
                else if (newState == GameState::MENU) {
                    std::cout << "[MAIN] >>> Creating MenuState <<<" << std::endl;
                    currentLobby = nullptr; // Clear lobby reference
                    stateManager.changeState(std::make_unique<MenuState>(reg, backend));
                }
            }
            
            // Handle lobby input (check for key presses)
            if (stateManager.getCurrentState() == GameState::LOBBY && currentLobby) {
                // Poll events to update input state
                backend->pollEvents();
                
                // Check for specific keys using InputManager
                input::InputManager& inputMgr = input::InputManager::getInstance();
                
                static bool lastEnterState = false;
                static bool lastUpState = false;
                static bool lastDownState = false;
                static bool lastCState = false;
                static bool lastRState = false;
                static bool lastEscState = false;
                
                bool enterPressed = inputMgr.isKeyPressed(input::Key::Enter);
                bool upPressed = inputMgr.isKeyPressed(input::Key::Up);
                bool downPressed = inputMgr.isKeyPressed(input::Key::Down);
                bool cPressed = inputMgr.isKeyPressed(input::Key::C);
                bool rPressed = inputMgr.isKeyPressed(input::Key::R);
                bool escPressed = inputMgr.isKeyPressed(input::Key::Escape);
                
                // Detect rising edge (key just pressed, not held)
                if (enterPressed && !lastEnterState) {
                    currentLobby->handleKeyPress(13); // ENTER
                }
                if (upPressed && !lastUpState) {
                    currentLobby->handleKeyPress(72); // UP
                }
                if (downPressed && !lastDownState) {
                    currentLobby->handleKeyPress(80); // DOWN
                }
                if (cPressed && !lastCState) {
                    currentLobby->handleKeyPress(67); // C
                }
                if (rPressed && !lastRState) {
                    currentLobby->handleKeyPress(82); // R
                }
                if (escPressed && !lastEscState) {
                    currentLobby->handleKeyPress(27); // ESC
                }
                
                lastEnterState = enterPressed;
                lastUpState = upPressed;
                lastDownState = downPressed;
                lastCState = cPressed;
                lastRState = rPressed;
                lastEscState = escPressed;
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
