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

class RTypeGame : public InstanceGame {
private:
    registry _registry;
    graphics::IGraphicsBackend* _backend;
    GameStateManager _stateManager;
    
    std::queue<std::shared_ptr<IPacket>> _incomingPackets;
    std::queue<std::shared_ptr<IPacket>> _outgoingPackets;
    std::mutex _incomingMutex;
    std::mutex _outgoingMutex;
    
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
};

#endif /* !RTYPEGAME_HPP_ */