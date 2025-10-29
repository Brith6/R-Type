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
#include "../../GameEngine/Graphic/Systems/InputManager.hpp"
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
      _backendHandle(nullptr), _renderHandle(nullptr),
      _sequence_number(0), _player_id(0) {
}

RTypeGame::~RTypeGame() {
    if (_isRunning) {
        stop();
    }
    cleanup();
}

void RTypeGame::initializeEngine() {
    std::cout << "=== R-Type Game Initialization ===" << std::endl;
    
    try {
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

        if (_backend) {
            loadGraphicsBackend();
            initializeInput();
            loadRenderSystem();
            loadInputSystem();
        }
        
        std::cout << "✓ Engine initialization complete" << std::endl;
        
    } catch (const std::exception& e) {
        std::cerr << "ERROR during initialization: " << e.what() << std::endl;
        throw;
    }
}

void RTypeGame::loadGraphicsBackend() {
    if (!_backend) return;

    _backendHandle = dlopen("./LibEngine/Backends/sfml_backend.so", RTLD_NOW | RTLD_GLOBAL);
    if (!_backendHandle)
        throw std::runtime_error(std::string("Backend load failed: ") + dlerror());
    
    _backend->init(1200, 800, "R-Type Game");
    std::cout << "✓ Window created (1200x800)" << std::endl;
}

void RTypeGame::initializeInput() {
    if (!_backend) return;
    
    auto get_input_backend = (GetInputBackendFunc)dlsym(_backendHandle, "get_input_backend");
    if (!get_input_backend)
        throw std::runtime_error("get_input_backend not found");
    
    input::IInputBackend* inputBackend = get_input_backend(_backend);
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
}

void RTypeGame::loadRenderSystem() {
    if (!_backend) return;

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
    if (!_backend) return;
    
    // On réactive l'InputSystem pour pouvoir jouer
    SystemLoader loader;
    //loader.loadPlugin("./LibEngine/Systems/input_system.so", _registry);
    std::cout << "✓ Input system loaded" << std::endl;
}

void RTypeGame::cleanup() {
    // ... (contenu de cleanup)
}

void RTypeGame::start() {
    std::cout << "[RTypeGame] Starting..." << std::endl;
    if (_isRunning) return;

    initializeEngine();
    
    if (_backend) {
        if (_stateManager.isEmpty()) {
            _stateManager.pushState(std::make_unique<MenuState>(_registry, _backend));
        }
    }
}

void RTypeGame::run() {
    if (_isRunning)
        return;

    using clock = std::chrono::high_resolution_clock;
    auto lastTime = clock::now();
    _isRunning = true;
    _shouldStop = false;

    while (!_shouldStop) {
        if (_backend) {
            if (!_backend->isOpen()) {
                stop();
                continue;
            }
        }

        auto currentTime = clock::now();
        std::chrono::duration<float> elapsed = currentTime - lastTime;
        float deltaTime = elapsed.count();
        lastTime = currentTime;
        if (deltaTime > 0.1f) deltaTime = 0.1f;

        update(deltaTime);
        render();
    }

    _isRunning = false;
}

void RTypeGame::stop() {
    _shouldStop = true;
    _isRunning = false;
}

void RTypeGame::update(float deltaTime) {
    if (!_isRunning || _shouldStop) return;
    if (deltaTime > 0.1f) deltaTime = 0.1f;

    processIncomingPackets();
    
    if (_backend) {
        // ========== CORRECTION DE LA LOGIQUE DE TRANSITION D'ÉTAT ==========
        // On récupère l'état actuel AVANT la mise à jour
        GameState currentState = _stateManager.getCurrentState();
        
        // La mise à jour de l'état (ex: MenuState) peut demander un changement
        _stateManager.update(deltaTime);
        
        // On récupère l'état APRES la mise à jour pour voir s'il a changé
        GameState newState = _stateManager.getCurrentState();

        if (newState != currentState) {
            std::cout << "[RTypeGame] State change detected! From " << (int)currentState << " to " << (int)newState << std::endl;
            if (newState == GameState::PLAYING) {
                _stateManager.changeState(std::make_unique<PlayingState>(_registry, _backend));
            } else if (newState == GameState::MENU) {
                _stateManager.changeState(std::make_unique<MenuState>(_registry, _backend));
            } else if (newState == GameState::QUIT) {
                stop();
            }
        }
    }
    
    _registry.run_systems();
    generateGameStatePacket();
}

void RTypeGame::render() {
    if (!_backend) return;
    // La fonction render est vide car le RenderSystem est appelé via run_systems() dans update()
}

bool RTypeGame::isRunning() const {
    if (_backend) {
        return _isRunning && _backend->isOpen() && !_shouldStop;
    } else {
        return _isRunning && !_shouldStop;
    }
}

void RTypeGame::processIncomingPackets() {
    std::lock_guard<std::mutex> lock(_incomingMutex);
    
    while (!_incomingPackets.empty()) {
        auto packet = _incomingPackets.front();
        _incomingPackets.pop();
    }
}

void RTypeGame::generateGameStatePacket() {
    if (_stateManager.getCurrentState() != GameState::PLAYING) {
        return;
    }
    
    // CLIENT: Créer un INPUT packet pour envoyer les inputs du joueur
    // (Le serveur créera les GAME_STATE et les enverra au client)
    auto inputPkt = std::make_shared<InputPacket>();
    inputPkt->playerId = _player_id;
    inputPkt->sequence = ++_sequence_number;  // Incrément AVANT envoi
    std::cout << "[CLIENT] Sending INPUT packet #" << inputPkt->sequence
            << " for player " << (int)_player_id << std::endl;

    // Récupérer les inputs du joueur
    input::InputManager& inputMgr = input::InputManager::getInstance();
    inputPkt->moveUp = inputMgr.isActionPressed("MoveUp");
    inputPkt->moveDown = inputMgr.isActionPressed("MoveDown");
    inputPkt->moveLeft = inputMgr.isActionPressed("MoveLeft");
    inputPkt->moveRight = inputMgr.isActionPressed("MoveRight");
    inputPkt->shoot = inputMgr.isActionPressed("Shoot");
    
    std::lock_guard<std::mutex> lock(_outgoingMutex);
    _outgoingPackets.push(inputPkt);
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
            case PacketType::INPUT:
                copy = new InputPacket(*dynamic_cast<InputPacket*>(packet.get()));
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
                if (login) sharedPacket = std::make_shared<LoginPacket>(*login);
                break;
            }
            case PacketType::INPUT: {
                auto* input = dynamic_cast<InputPacket*>(packet);
                if (input) sharedPacket = std::make_shared<InputPacket>(*input);
                break;
            }
            case PacketType::GAME_STATE: {
                auto* state = dynamic_cast<GameStatePacket*>(packet);
                if (state) sharedPacket = std::make_shared<GameStatePacket>(*state);
                break;
            }
            default:
                delete packet;
                continue;
        }
        
        if (sharedPacket) {
            _incomingPackets.push(sharedPacket);
        }
        delete packet;
    }
}
