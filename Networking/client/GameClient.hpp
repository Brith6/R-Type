#pragma once

#include <boost/asio.hpp>
#include "ClientHub.hpp"
#include "ClientRoom.hpp"
#include "../../RType-Game/States/GameStateManager.hpp"
#include "../../RType-Game/States/LobbyState.hpp"
#include "../../GameEngine/Graphic/back_lib/IGraphicsBackend.hpp"
#include <memory>

/**
 * @brief Orchestrateur client (TCP Lobby → UDP Game)
 */
class GameClient {
public:
    GameClient();
    ~GameClient();
    
    void run();

private:
    void initializeLobby();
    void transitionToGame(uint16_t roomPort);
    void transitionToLobby();
    
    boost::asio::io_context _io_context;
    
    // TCP (Lobby) - ClientHub gère PacketsManager automatiquement!
    std::shared_ptr<ClientHub> _client_hub;
    std::unique_ptr<LobbyState> _lobby_state;
    
    // UDP (Game)
    std::unique_ptr<ClientRoom> _client_room;
    
    // Shared
    graphics::IGraphicsBackend* _backend;
    GameStateManager _state_manager;
    
    bool _in_lobby;
    bool _running;
};