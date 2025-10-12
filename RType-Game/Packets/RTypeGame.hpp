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
#include <thread>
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
    
    std::thread _gameThread;
    bool _isRunning;
    bool _shouldStop;
    
    void gameLoop();
    void processIncomingPackets();
    void generateGameStatePacket();

public:
    RTypeGame(graphics::IGraphicsBackend* backend);
    ~RTypeGame();
    
    void start() override;
    void stop() override;
    void update(float deltaTime);  // Nouveau: update depuis le thread principal
    void render();                  // Nouveau: render depuis le thread principal
    std::vector<IPacket*> getData() override;
    void setData(std::vector<IPacket*> listData) override;
};

#endif /* !RTYPEGAME_HPP_ */