/*
** EPITECH PROJECT, 2025
** G-CPP-500-COT-5-1-rtype-2
** File description:
** RTypeGame
*/

#ifndef RTYPEGAME_HPP_
#define RTYPEGAME_HPP_

#include "InstanceGame.hpp"
#include "../States/GameStateManager.hpp"
#include "../../GameEngine/Registry/Registry.hpp"
#include "../../GameEngine/Graphic/back_lib/IGraphicsBackend.hpp"
#include "IPacket.hpp"
#include <queue>
#include <mutex>
#include <memory>
#include "GameStatePacket.hpp"
#include <unordered_map>

class RTypeGame : public InstanceGame {
private:
    registry _registry;
    graphics::IGraphicsBackend* _backend;
    GameStateManager _stateManager;
    
    // Client-side copy of server state (network-driven)
    registry _client_registry;
    bool _network_mode;
    uint32_t _last_received_frame;
    // Mapping serveur entityId -> client registry entity
    std::unordered_map<uint32_t, registry::entity_t> _entity_map;
    
    std::queue<std::shared_ptr<IPacket>> _incomingPackets;
    std::queue<std::shared_ptr<IPacket>> _outgoingPackets;
    std::mutex _incomingMutex;
    std::mutex _outgoingMutex;
    
    // Optimization: track last input state to avoid sending duplicate idle INPUT packets
    bool _last_moveUp{false};
    bool _last_moveDown{false};
    bool _last_moveLeft{false};
    bool _last_moveRight{false};
    bool _last_shoot{false};
    
    bool _isRunning;
    bool _shouldStop;
    
    void* _backendHandle;
    void* _renderHandle;
    
    // Initialization methods
    void initializeEngine();
    void loadGraphicsBackend();
    void initializeInput();
    void loadRenderSystem();
    void loadInputSystem();
    void cleanup();
    
    // Packet processing
    void processIncomingPackets();
    void generateGameStatePacket();

public:
    // Le constructeur est simple : il prend un backend, qui peut être nullptr.
    RTypeGame(graphics::IGraphicsBackend* backend);
    ~RTypeGame();
    
    // Main game lifecycle
    void start() override;
    void stop() override;
    void run();
    void update(float deltaTime);
    void render();
    bool isRunning() const;
    
    // Packet management
    std::vector<IPacket*> getData() override;
    void setData(std::vector<IPacket*> listData) override;

    // Network mode helpers
    // Apply a GameState received from the server to the client registry
    void applyGameState(const GameStatePacket& gameState);
public:
    void enableNetworkMode(bool enable) { _network_mode = enable; }
    registry& getClientRegistry() { return _client_registry; }
};

#endif /* !RTYPEGAME_HPP_ */