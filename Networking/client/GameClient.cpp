#include "GameClient.hpp"
#include <iostream>

GameClient::GameClient()
    : _in_lobby(true)
    , _running(true)
    , _backend(nullptr)
{
    _client_hub = std::make_shared<ClientHub>(_io_context);
    
    // TODO: Load graphics backend
    // _backend = loadBackend();
}

GameClient::~GameClient() {
    // Cleanup
}

void GameClient::run() {
    // Connect to ServerHub
    if (!_client_hub->connect("localhost", 4242)) {
        std::cerr << "[GameClient] Failed to connect to server!" << std::endl;
        return;
    }
    
    // Login automatique
    _client_hub->login("Player1", "password");
    
    initializeLobby();
    
    // Main loop
    while (_running) {
        if (_in_lobby) {
            float deltaTime = 0.016f;  // ~60 FPS
            
            _lobby_state->update(deltaTime);
            _lobby_state->render();
            
            // Check transition
            if (_lobby_state->shouldJoinRoom()) {
                auto [roomId, roomPort] = _lobby_state->getRoomToJoin();
                transitionToGame(roomPort);
            }
            
            // Handle input
            // TODO: Get actual input from backend
            _lobby_state->handleKeyPress(0);
            
        } else {
            // Game mode
            _client_room->run();
            
            // Check if should return to lobby
            // TODO: Detect game over
            // transitionToLobby();
        }
        
        _io_context.poll();
    }
}

void GameClient::initializeLobby() {
    std::cout << "[GameClient] Initializing lobby..." << std::endl;
    
    // LobbyState ne prend que ClientHub (plus de PacketsManager séparé!)
    _lobby_state = std::make_unique<LobbyState>(
        _client_hub, _backend
    );
    
    _lobby_state->enter();
    _in_lobby = true;
}

void GameClient::transitionToGame(uint16_t roomPort) {
    std::cout << "[GameClient] Transitioning to game on port " << roomPort << std::endl;
    
    // On garde la connexion TCP (pourrait servir pour chat, etc.)
    // Juste connecter UDP en parallèle
    _client_room = std::make_unique<ClientRoom>(_io_context, "localhost", roomPort);
    
    _in_lobby = false;
}

void GameClient::transitionToLobby() {
    std::cout << "[GameClient] Returning to lobby..." << std::endl;
    
    // Cleanup game UDP
    _client_room.reset();
    
    // TCP déjà connecté, juste réinitialiser lobby
    initializeLobby();
}