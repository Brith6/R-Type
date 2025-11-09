#pragma once

#include "GameStateManager.hpp"
#include "../Packets/LobbyPacket.hpp"
#include "../../Networking/client/ClientHub.hpp"
#include "../../GameEngine/Graphic/back_lib/IGraphicsBackend.hpp"
#include <vector>
#include <memory>
#include <chrono>

/**
 * @brief État du jeu pour le lobby (ADAPTÉ AU REPO ACTUEL)
 * Implémente IState (pas IGameState!)
 */
class LobbyState : public IState {
public:
    LobbyState(std::shared_ptr<ClientHub> clientHub,
               graphics::IGraphicsBackend* backend);
    ~LobbyState() override = default;
    
    // IState interface
    void enter() override;
    void exit() override;
    void update(float deltaTime) override;
    void render() override;
    GameState getNextState() const override;
    
    // Input handling (appelé depuis main)
    void handleKeyPress(int key);
    void handleTextInput(char character);
    
    // Getters pour transition
    bool shouldJoinRoom() const { return _should_join_room; }
    uint16_t getRoomPort() const { return _selected_room_port; }
    uint32_t getRoomId() const { return _selected_room_id; }
    std::pair<uint32_t, uint16_t> getRoomToJoin() const { 
        return {_selected_room_id, _selected_room_port}; 
    }

private:
    // Networking (ClientHub gère tout!)
    std::shared_ptr<ClientHub> _client_hub;
    graphics::IGraphicsBackend* _backend;
    void* _font;  // Font handle for UI rendering
    
    // Rooms data
    std::vector<RoomInfo> _available_rooms;
    int _selected_index;
    uint32_t _selected_room_id;
    uint16_t _selected_room_port;
    bool _should_join_room;
    GameState _next_state;
    
    // UI state
    enum class UIMode {
        LOADING,
        ROOM_LIST,
        CREATE_ROOM,
        ERROR
    };
    UIMode _ui_mode;
    std::string _create_room_input;
    std::string _error_message;
    
    // Timing
    std::chrono::steady_clock::time_point _last_refresh;
    float _refresh_cooldown;
    
    // Actions
    void requestRoomList();
    void createRoom();
    void joinRoom(uint32_t roomId);
    
    // ClientHub callbacks setup
    void setupCallbacks();
    
    // Rendering
    void renderRoomList();
    void renderCreateRoomDialog();
    void renderLoading();
    void renderError();
};