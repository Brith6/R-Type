/*
** EPITECH PROJECT, 2025
** G-CPP-500-COT-5-1-rtype-2
** File description:
** RTypeGame - Game Logic with Integrated Initialization
*/

#include "RTypeGame.hpp"
#include "../States/MenuState.hpp"
#include "../States/PlayingState.hpp"
#include "LoginPacket.hpp"
#include "InputPacket.hpp"
#include "GameStatePacket.hpp"
#include "../../GameEngine/Registry/SystemLoader.hpp"
#include <iostream>
#include <chrono>
#include <dlfcn.h>
#include "../../GameEngine/Graphic/Components/hpp/Transform.hpp"
#include "../../GameEngine/Graphic/Components/hpp/Drawable.hpp"
#include "../../GameEngine/Graphic/Components/hpp/Text.hpp"
#include "../../GameEngine/Graphic/Components/hpp/Camera.hpp"
#include "../../GameEngine/Physics/Components/Movement.hpp"
#include "../../GameEngine/Physics/Components/Physics.hpp"
#include "../../GameEngine/Physics/Components/Collider.hpp"
#include "../Components/Player.hpp"
#include "../Components/Enemy.hpp"
#include "../Components/Projectile.hpp"
#include "../Components/Tag.hpp"

typedef graphics::IGraphicsBackend* (*CreateBackendFunc)();
typedef void (*DestroyBackendFunc)(graphics::IGraphicsBackend*);
typedef input::IInputBackend* (*GetInputBackendFunc)(graphics::IGraphicsBackend*);

RTypeGame::RTypeGame(graphics::IGraphicsBackend* backend)
    : _backend(backend), _isRunning(false), _shouldStop(false), 
      _backendHandle(nullptr), _renderHandle(nullptr) {
}

RTypeGame::~RTypeGame() {
    stop();
    cleanup();
}

void RTypeGame::initializeEngine() {
    std::cout << "=== R-Type Game Initialization ===" << std::endl;
    
    try {
        // Register all components
        _registry.register_components<component::transform>();
        _registry.register_components<component::Drawable>();
        _registry.register_components<component::Text>();
        _registry.register_components<component::Camera>();
        _registry.register_components<PositionComponent>();
        _registry.register_components<VelocityComponent>();
        _registry.register_components<AccelerationComponent>();
        _registry.register_components<GravityComponent>();
        _registry.register_components<RigidbodyComponent>();
        _registry.register_components<BoundaryComponent>();
        _registry.register_components<ColliderComponent>();
        _registry.register_components<HealthComponent>();
        _registry.register_components<DamageComponent>();
        _registry.register_components<game::PlayerComponent>();
        _registry.register_components<game::EnemyComponent>();
        _registry.register_components<game::MovementPatternComponent>();
        _registry.register_components<game::ProjectileComponent>();
        _registry.register_components<game::PlayerTag>();
        _registry.register_components<game::EnemyTag>();
        _registry.register_components<game::ProjectileTag>();
        _registry.register_components<game::PowerUpTag>();
        _registry.register_components<game::ObstacleTag>();
        std::cout << "✓ Components registered" << std::endl;
        
        // Load graphics backend
        loadGraphicsBackend();
        
        // Initialize input
        initializeInput();
        
        // Load render system
        loadRenderSystem();
        
        // Load input system
        loadInputSystem();
        
        std::cout << "✓ Engine initialization complete" << std::endl;
        
    } catch (const std::exception& e) {
        std::cerr << "ERROR during initialization: " << e.what() << std::endl;
        throw;
    }
}

void RTypeGame::loadGraphicsBackend() {
    _backendHandle = dlopen("./LibEngine/Backends/sfml_backend.so", RTLD_NOW | RTLD_GLOBAL);
    if (!_backendHandle)
        throw std::runtime_error(std::string("Backend load failed: ") + dlerror());
    
    auto create_backend = (CreateBackendFunc)dlsym(_backendHandle, "create_backend");
    if (!create_backend)
        throw std::runtime_error("create_backend not found");
    
    if (!_backend) {
        _backend = create_backend();
        if (!_backend)
            throw std::runtime_error("Backend creation failed");
    }
    
    _backend->init(1200, 800, "R-Type Game");
    std::cout << "✓ Window created (1200x800)" << std::endl;
}

void RTypeGame::initializeInput() {
    auto get_input_backend = (GetInputBackendFunc)dlsym(_backendHandle, "get_input_backend");
    if (!get_input_backend)
        throw std::runtime_error("get_input_backend not found");
    
    input::IInputBackend* inputBackend = get_input_backend(_backend);
    if (!inputBackend)
        throw std::runtime_error("Input backend failed");
    
    input::InputManager& inputMgr = input::InputManager::getInstance();
    inputMgr.setBackend(inputBackend);
    
    // Create input actions
    inputMgr.createAction("MoveUp");
    inputMgr.createAction("MoveDown");
    inputMgr.createAction("MoveLeft");
    inputMgr.createAction("MoveRight");
    inputMgr.createAction("Shoot");
    inputMgr.createAction("Pause");
    
    // Bind keys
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
}

void RTypeGame::loadRenderSystem() {
    _renderHandle = dlopen("./LibEngine/Systems/render_system.so", RTLD_NOW);
    if (!_renderHandle)
        throw std::runtime_error(std::string("Render system load failed: ") + dlerror());
    
    auto set_backend = (void(*)(graphics::IGraphicsBackend*))dlsym(_renderHandle, "set_graphics_backend");
    if (!set_backend)
        throw std::runtime_error("set_graphics_backend not found");
    set_backend(_backend);
    
    auto register_render = (void(*)(registry&))dlsym(_renderHandle, "register_systems");
    if (!register_render)
        throw std::runtime_error("register_systems not found");
    register_render(_registry);
    
    std::cout << "✓ Render system loaded" << std::endl;
}

void RTypeGame::loadInputSystem() {
    SystemLoader loader;
    loader.loadPlugin("./LibEngine/Systems/input_system.so", _registry);
    std::cout << "✓ Input system loaded" << std::endl;
}

void RTypeGame::start() {
    std::cout << "[RTypeGame] Starting..." << std::endl;
    
    if (_isRunning) {
        return;
    }
    
    try {
        initializeEngine();
    } catch (const std::exception& e) {
        std::cerr << "Failed to initialize engine: " << e.what() << std::endl;
        return;
    }
    
    _stateManager.pushState(std::make_unique<MenuState>(_registry, _backend));
    
    std::cout << "\n=== Game Loop Starting ===" << std::endl;
    std::cout << "Controls:" << std::endl;
    std::cout << "  Menu: Z/S or ↑/↓ to navigate, Space to select" << std::endl;
    std::cout << "  Game: Z/Q/S/D or arrows to move, Space to shoot, Escape to menu" << std::endl;
    std::cout << std::endl;
    
    _isRunning = true;
    _shouldStop = false;
}

void RTypeGame::stop() {
    std::cout << "[RTypeGame] Stopping..." << std::endl;
    
    _shouldStop = true;
    _isRunning = false;
}

void RTypeGame::update(float deltaTime) {
    if (!_isRunning || _shouldStop) {
        return;
    }
    
    // Clamp deltaTime to avoid huge jumps
    if (deltaTime > 0.1f) 
        deltaTime = 0.1f;
    
    processIncomingPackets();
    
    GameState previousState = _stateManager.getCurrentState();
    _stateManager.update(deltaTime);
    GameState newState = _stateManager.getCurrentState();
    
    // Handle state transitions
    if (newState != previousState && newState != GameState::QUIT) {
        std::cout << "\n========================================" << std::endl;
        std::cout << "[RTypeGame] State transition detected!" << std::endl;
        std::cout << "  From: " << (int)previousState << std::endl;
        std::cout << "  To: " << (int)newState << std::endl;
        std::cout << "========================================\n" << std::endl;
        
        if (newState == GameState::PLAYING) {
            std::cout << "[RTypeGame] >>> Creating PlayingState <<<" << std::endl;
            _stateManager.changeState(std::make_unique<PlayingState>(_registry, _backend));
        }
        else if (newState == GameState::MENU) {
            std::cout << "[RTypeGame] >>> Creating MenuState <<<" << std::endl;
            _stateManager.changeState(std::make_unique<MenuState>(_registry, _backend));
        }
    }
    
    _registry.run_systems();
    generateGameStatePacket();
}

void RTypeGame::render() {
    if (!_isRunning || _shouldStop || !_backend) {
        return;
    }
    
    _backend->clear(0, 0, 0);
    _stateManager.render();
    _backend->display();
}

bool RTypeGame::isRunning() const {
    return _isRunning && _backend && _backend->isOpen() && !_shouldStop;
}

void RTypeGame::cleanup() {
    std::cout << "\n=== Game Cleanup ===" << std::endl;
    
    if (_backend) {
        auto destroy_backend = (DestroyBackendFunc)dlsym(_backendHandle, "destroy_backend");
        if (destroy_backend) 
            destroy_backend(_backend);
        _backend = nullptr;
    }
    
    if (_renderHandle) {
        dlclose(_renderHandle);
        _renderHandle = nullptr;
    }
    
    if (_backendHandle) {
        dlclose(_backendHandle);
        _backendHandle = nullptr;
    }
}

void RTypeGame::processIncomingPackets() {
    std::lock_guard<std::mutex> lock(_incomingMutex);
    
    while (!_incomingPackets.empty()) {
        auto packet = _incomingPackets.front();
        _incomingPackets.pop();
        
        switch (packet->getType()) {
            case PacketType::LOGIN: {
                auto* login = dynamic_cast<LoginPacket*>(packet.get());
                break;
            }
            
            case PacketType::INPUT: {
                auto* input = dynamic_cast<InputPacket*>(packet.get());
                break;
            }
            
            case PacketType::PING: {
                std::cout << "[RTypeGame] Received PING" << std::endl;
                break;
            }
            
            default:
                break;
        }
    }
}

void RTypeGame::generateGameStatePacket() {
    if (_stateManager.getCurrentState() != GameState::PLAYING) {
        return;
    }
    
    auto statePkt = std::make_shared<GameStatePacket>();
    statePkt->frame = 0;
    statePkt->score = 0;
    statePkt->gameOver = false;
    
    std::lock_guard<std::mutex> lock(_outgoingMutex);
    _outgoingPackets.push(statePkt);
}

std::vector<IPacket*> RTypeGame::getData() {
    std::lock_guard<std::mutex> lock(_outgoingMutex);
    std::vector<IPacket*> result;
    
    while (!_outgoingPackets.empty()) {
        auto packet = _outgoingPackets.front();
        _outgoingPackets.pop();
        
        IPacket* copy = nullptr;
        
        switch (packet->getType()) {
            case PacketType::GAME_STATE:
                copy = new GameStatePacket(*dynamic_cast<GameStatePacket*>(packet.get()));
                break;
            default:
                break;
        }
        
        if (copy) {
            result.push_back(copy);
        }
    }
    
    return result;
}

void RTypeGame::setData(std::vector<IPacket*> listData) {
    std::lock_guard<std::mutex> lock(_incomingMutex);
    
    for (auto* packet : listData) {
        if (!packet) continue;
        
        std::shared_ptr<IPacket> sharedPacket;
        
        switch (packet->getType()) {
            case PacketType::LOGIN: {
                auto* login = dynamic_cast<LoginPacket*>(packet);
                if (login) {
                    sharedPacket = std::make_shared<LoginPacket>(*login);
                }
                break;
            }
            
            case PacketType::INPUT: {
                auto* input = dynamic_cast<InputPacket*>(packet);
                if (input) {
                    sharedPacket = std::make_shared<InputPacket>(*input);
                }
                break;
            }
            
            case PacketType::GAME_STATE: {
                auto* state = dynamic_cast<GameStatePacket*>(packet);
                if (state) {
                    sharedPacket = std::make_shared<GameStatePacket>(*state);
                }
                break;
            }
            
            default:
                continue;
        }
        
        if (sharedPacket) {
            _incomingPackets.push(sharedPacket);
        }
    }
}
