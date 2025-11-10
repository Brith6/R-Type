/*
** EPITECH PROJECT, 2025
** G-CPP-500-COT-5-1-rtype-2
** File description:
** RTypeGame - Game Logic with Integrated Initialization
*/

#include "RTypeGame.hpp"
#include "../States/MenuState.hpp"
#include "../States/PlayingState.hpp"
#include "../../Networking/LoginPackets.hpp"
#include "InputPacket.hpp"
#include "GameStatePacket.hpp"
#include "../../GameEngine/Registry/SystemLoader.hpp"
#include "../../GameEngine/Graphic/Systems/InputManager.hpp"
#include <iostream>
#include <chrono>
#include <dlfcn.h>
#include <unordered_set>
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
            _network_mode(false), _game_started(false), _last_received_frame(0), _my_player_id(255) {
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
        // Register components on main registry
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
        
        // Also register components on client registry for network mode
        _client_registry.register_components<component::transform>();
        _client_registry.register_components<component::Drawable>();
        _client_registry.register_components<component::Text>();
        _client_registry.register_components<component::Camera>();
        _client_registry.register_components<HealthComponent>();
        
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
    
    // Register render system on both registries
    register_render(_registry);
    register_render(_client_registry);  // Also register on client registry for network mode
    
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
        // In network mode, don't push any state - we'll render client_registry directly
        if (_network_mode) {
            std::cout << "[RTypeGame] Network mode - no state needed, will render server entities" << std::endl;
            // Create background in network mode
            createNetworkBackground();
        } else {
            // Non-network mode: use regular menu
            if (_stateManager.isEmpty()) {
                _stateManager.pushState(std::make_unique<MenuState>(_registry, _backend));
            }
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
                std::cout << "[RTypeGame] Window closed, stopping game..." << std::endl;
                stop();
                break;  // Exit immediately instead of continue
            }
        }

        auto currentTime = clock::now();
        std::chrono::duration<float> elapsed = currentTime - lastTime;
        float deltaTime = elapsed.count();
        lastTime = currentTime;
        if (deltaTime > 0.1f) deltaTime = 0.1f;

        try {
            update(deltaTime);
            render();
        } catch (const std::exception& e) {
            std::cerr << "[RTypeGame] Exception in game loop: " << e.what() << std::endl;
            stop();
            break;
        }
    }

    std::cout << "[RTypeGame] Game loop ended cleanly" << std::endl;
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
    
    // In network mode, we don't use the state manager - we just render server entities
    if (_network_mode) {
        // In network mode, client_registry contains server entities
        // Just run render system to display them (no local game logic)
        _client_registry.run_systems();
        generateGameStatePacket();  // Send player inputs to server
        return;
    }
    
    // Non-network mode: use regular state manager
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
        if (!packet) continue;

        switch (packet->getType()) {
            case PacketType::LOGIN_RESPONSE: {
                auto loginResp = std::dynamic_pointer_cast<LoginResponsePacket>(packet);
                if (loginResp && loginResp->success) {
                    _my_player_id = loginResp->playerID;
                    std::cout << "[CLIENT] Received player ID: " << (int)_my_player_id << std::endl;
                }
                break;
            }
            case PacketType::GAME_STATE: {
                auto gameState = std::dynamic_pointer_cast<GameStatePacket>(packet);
                if (gameState) {
                    // Appliquer l'état reçu si on est en mode réseau
                    if (_network_mode) {
                        applyGameState(*gameState);
                    }
                }
                break;
            }
            default:
                // autres paquets gérés ailleurs (login/input) — on les stocke si besoin
                break;
        }
    }
}

void RTypeGame::applyGameState(const GameStatePacket& gameState) {
    // Mise à jour simple du registry client à partir d'un GameStatePacket
    // Contrat minimal : mettre à jour position/rotation et health des entités
    // Ignorer les paquets plus anciens que le dernier traité
    if (gameState.frame <= _last_received_frame) {
        std::cout << "[CLIENT] Ignoring old GameState frame " << gameState.frame
                  << " (last=" << _last_received_frame << ")" << std::endl;
        return;
    }
    _last_received_frame = gameState.frame;

    // Track des entités présentes dans l'état serveur
    std::unordered_set<uint32_t> presentIds;
    presentIds.reserve(gameState.entities.size());

    for (const auto& snap : gameState.entities) {
        presentIds.insert(snap.entityId);

        registry::entity_t localEntity;
        auto it = _entity_map.find(snap.entityId);
        bool isNewEntity = (it == _entity_map.end());
        
        if (isNewEntity) {
            // créer une entité locale pour cette entité serveur
            localEntity = _client_registry.spawn_entity();
            _entity_map[snap.entityId] = localEntity;
            std::cout << "[CLIENT] Created local entity " << localEntity << " for server id " << snap.entityId << std::endl;
        } else {
            localEntity = it->second;
        }

        // Assurer que les components sont enregistrés (devrait l'être via initializeEngine)
        try {
            _client_registry.register_components<component::transform>();
            _client_registry.register_components<HealthComponent>();
            _client_registry.register_components<component::Drawable>();
        } catch (...) {
            // ignore si déjà enregistrés ou si tout n'est pas disponible
        }

        // Mettre à jour les composants
        _client_registry.emplace_component<component::transform>(localEntity,
            component::transform(snap.x, snap.y, snap.rotation, 1.0f, 1.0f));

        _client_registry.emplace_component<HealthComponent>(localEntity, HealthComponent{snap.health});
        
        // Si c'est une nouvelle entité non-joueur (ennemi), ajouter le sprite
        if (isNewEntity && snap.type == 1) {  // type 1 = ennemi
            component::Drawable drawable;
            drawable.texturePath = "Assets/Textures/Enemy/enemy_1.png";  // Default enemy sprite
            drawable.tint = {255, 255, 255, 255};
            drawable.visible = true;
            drawable.layer = 2;
            drawable.hasTextureRect = true;
            drawable.textureRect.x = 0;
            drawable.textureRect.y = 0;
            drawable.textureRect.width = 32;
            drawable.textureRect.height = 32;
            drawable.isAnimated = false;
            drawable.originX = 0.f;
            drawable.originY = 0.f;
            drawable.flipHorizontal = false;
            drawable.flipVertical = false;
            _client_registry.emplace_component<component::Drawable>(localEntity, drawable);
            std::cout << "[CLIENT] Added enemy sprite to entity " << localEntity << std::endl;
        }
        
        // Si c'est une nouvelle entité projectile, ajouter le sprite de bullet
        if (isNewEntity && snap.type == 2) {  // type 2 = projectile
            component::Drawable drawable;
            drawable.texturePath = "Assets/Textures/Bullet/bullet_1.png";
            drawable.tint = {255, 255, 255, 255};
            drawable.visible = true;
            drawable.layer = 2;
            drawable.isAnimated = false;
            drawable.hasTextureRect = false;
            drawable.originX = 0.f;
            drawable.originY = 0.f;
            drawable.flipHorizontal = false;
            drawable.flipVertical = false;
            _client_registry.emplace_component<component::Drawable>(localEntity, drawable);
            std::cout << "[CLIENT] Added projectile sprite to entity " << localEntity << std::endl;
        }
        
        // Si c'est une nouvelle entité joueur, ajouter le sprite du joueur
        if (isNewEntity && snap.type == 0) {
            component::Drawable drawable;
            drawable.texturePath = "Assets/Textures/Ship/ship_1.png";
            
            // Differentiate our player (bright) vs other players (dimmed)
            if (snap.playerId == _my_player_id) {
                // Our player: full brightness
                drawable.tint = {255, 255, 255, 255};
                std::cout << "[CLIENT] Added MY player sprite (ID " << (int)snap.playerId << ") to entity " << localEntity << std::endl;
            } else {
                // Other player: dimmed (semi-transparent or tinted)
                drawable.tint = {150, 150, 200, 200};  // Slightly blue and transparent
                std::cout << "[CLIENT] Added OTHER player sprite (ID " << (int)snap.playerId << ") to entity " << localEntity << std::endl;
            }
            
            drawable.visible = true;
            drawable.layer = 3;
            drawable.hasTextureRect = true;
            drawable.textureRect.x = 0;
            drawable.textureRect.y = 0;
            drawable.textureRect.width = 32;
            drawable.textureRect.height = 32;
            drawable.isAnimated = false;
            drawable.originX = 0.f;
            drawable.originY = 0.f;
            drawable.flipHorizontal = false;
            drawable.flipVertical = false;
            _client_registry.emplace_component<component::Drawable>(localEntity, drawable);
        }
        
        // Log réduit: ne pas afficher chaque entité à chaque frame
        // std::cout << "[CLIENT] Updated entity " << localEntity << " (srvId=" << snap.entityId 
        //           << ") pos=(" << snap.x << "," << snap.y << ") hp=" << snap.health << std::endl;
    }
    
    // Log périodique: afficher un résumé toutes les 60 frames
    static uint32_t clientLogCounter = 0;
    if (++clientLogCounter >= 60) {
        clientLogCounter = 0;
        std::cout << "[CLIENT] Received GAME_STATE - " << gameState.entities.size() 
                  << " entities updated" << std::endl;
    }

    // Supprimer les entités locales qui ne sont plus présentes côté serveur
    for (auto it = _entity_map.begin(); it != _entity_map.end();) {
        if (presentIds.find(it->first) == presentIds.end()) {
            // kill entity and erase mapping
            _client_registry.kill_entity(it->second);
            std::cout << "[CLIENT] Removed local entity " << it->second << " for missing server id " << it->first << std::endl;
            it = _entity_map.erase(it);
        } else {
            ++it;
        }
    }
}

void RTypeGame::generateGameStatePacket() {
    // *** Don't send inputs until game has started (START_GAME received) ***
    if (!_game_started) {
        return;
    }
    
    // *** In network mode, we don't use states - skip state check ***
    if (!_network_mode && _stateManager.getCurrentState() != GameState::PLAYING) {
        _first_input_sent = false;  // Reset for next game session
        return;
    }
    
    // CLIENT: Créer un INPUT packet pour envoyer les inputs du joueur
    // (Le serveur créera les GAME_STATE et les enverra au client)
    
    // Récupérer les inputs du joueur
    input::InputManager& inputMgr = input::InputManager::getInstance();
    bool moveUp = inputMgr.isActionPressed("MoveUp");
    bool moveDown = inputMgr.isActionPressed("MoveDown");
    bool moveLeft = inputMgr.isActionPressed("MoveLeft");
    bool moveRight = inputMgr.isActionPressed("MoveRight");
    bool shoot = inputMgr.isActionPressed("Shoot");
    
    // === OPTIMIZATION: Send INPUT if changed OR if any button pressed ===
    // Send continuously while moving to maintain server-side movement
    bool inputChanged = (moveUp != _last_moveUp) || 
                       (moveDown != _last_moveDown) || 
                       (moveLeft != _last_moveLeft) || 
                       (moveRight != _last_moveRight) || 
                       (shoot != _last_shoot);
    
    bool anyInputPressed = moveUp || moveDown || moveLeft || moveRight || shoot;
    
    // IMPORTANT: Always send first INPUT packet to register with server
    // Also send if input changed OR if any button is currently pressed
    if (!inputChanged && !anyInputPressed && _first_input_sent) {
        // No input and no button pressed - don't send packet (save bandwidth)
        return;
    }
    
    _first_input_sent = true;  // Mark that we've sent at least one packet
    
    // Update tracking state
    _last_moveUp = moveUp;
    _last_moveDown = moveDown;
    _last_moveLeft = moveLeft;
    _last_moveRight = moveRight;
    _last_shoot = shoot;
    
    auto inputPkt = std::make_shared<InputPacket>();
    inputPkt->playerId = 0;  // TODO: Récupérer le vrai ID du joueur
    inputPkt->sequence = 0;  // TODO: Incrémenter le numéro de séquence
    
    inputPkt->moveUp = moveUp;
    inputPkt->moveDown = moveDown;
    inputPkt->moveLeft = moveLeft;
    inputPkt->moveRight = moveRight;
    inputPkt->shoot = shoot;
    
    std::lock_guard<std::mutex> lock(_outgoingMutex);
    _outgoingPackets.push(inputPkt);
    
    std::cout << "[CLIENT] Sent INPUT packet (up=" << moveUp << " down=" << moveDown 
              << " left=" << moveLeft << " right=" << moveRight << " shoot=" << shoot << ")" << std::endl;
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

void RTypeGame::createNetworkBackground() {
    // Create background entity in client registry
    auto bgEntity = _client_registry.spawn_entity();
    
    // Transform at origin - same scale as PlayingState
    _client_registry.emplace_component<component::transform>(bgEntity, 0.f, 0.f, 0.f, 1.f, 1.f);
    
    // Background drawable - same texture as PlayingState
    component::Drawable bg;
    bg.texturePath = "Assets/Textures/Background/bg-stars.png";
    bg.tint = {255, 255, 255, 255};
    bg.visible = true;
    bg.layer = 0;  // Background layer (drawn first)
    bg.isAnimated = false;
    bg.hasTextureRect = false;
    bg.originX = 0.f;
    bg.originY = 0.f;
    bg.flipHorizontal = false;
    bg.flipVertical = false;
    _client_registry.emplace_component<component::Drawable>(bgEntity, bg);
    
    std::cout << "[RTypeGame] Network background created" << std::endl;
}

