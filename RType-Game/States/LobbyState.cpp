#include "LobbyState.hpp"
#include <iostream>

LobbyState::LobbyState(std::shared_ptr<ClientHub> clientHub,
                       graphics::IGraphicsBackend* backend)
    : _client_hub(clientHub)
    , _backend(backend)
    , _font(nullptr)
    , _selected_index(0)
    , _selected_room_id(0)
    , _selected_room_port(0)
    , _should_join_room(false)
    , _next_state(GameState::PLAYING)
    , _ui_mode(UIMode::LOADING)
    , _refresh_cooldown(3.0f)
{
    setupCallbacks();
    
    // Load font for UI
    if (_backend) {
        _font = _backend->loadFont("Assets/arial/ARIAL.TTF", 24);
        if (!_font) {
            std::cerr << "[LobbyState] WARNING: Failed to load font, UI will use fallback" << std::endl;
        } else {
            std::cout << "[LobbyState] Font loaded successfully" << std::endl;
        }
    }
}

void LobbyState::enter() {
    std::cout << "[LobbyState] Entering lobby" << std::endl;
    
    _selected_index = 0;
    _should_join_room = false;
    _ui_mode = UIMode::LOADING;
    _available_rooms.clear();
    _next_state = GameState::LOBBY;  // Stay in LOBBY until we join a room
    
    requestRoomList();
}

void LobbyState::exit() {
    std::cout << "[LobbyState] Exiting lobby" << std::endl;
}

void LobbyState::update(float deltaTime) {
    // ClientHub gère automatiquement les packets avec callbacks!
    _client_hub->update();
    
    // NOTE: Keyboard input handling moved to main loop
    // The main application should call handleKeyPress() when keys are detected
    
    // Auto-refresh room list
    auto now = std::chrono::steady_clock::now();
    auto elapsed = std::chrono::duration_cast<std::chrono::seconds>(
        now - _last_refresh
    ).count();
    
    if (elapsed >= _refresh_cooldown && _ui_mode == UIMode::ROOM_LIST) {
        requestRoomList();
    }
}

void LobbyState::render() {
    if (!_backend) {
        std::cerr << "[LobbyState] ERROR: No backend!" << std::endl;
        return;
    }
    
    _backend->clear(0, 0, 50);  // Dark blue background instead of black
    
    // If no font, just display colored background to show rendering works
    if (!_font) {
        std::cerr << "[LobbyState] WARNING: No font loaded, skipping text rendering" << std::endl;
        _backend->display();
        return;
    }
    
    // Title
    component::Color white = {255, 255, 255, 255};
    _backend->drawText(_font, "R-TYPE LOBBY", 400, 50, white, 0.0f, 1.0f, 1.0f);
    
    switch (_ui_mode) {
        case UIMode::LOADING:
            renderLoading();
            break;
        case UIMode::ROOM_LIST:
            renderRoomList();
            break;
        case UIMode::CREATE_ROOM:
            renderCreateRoomDialog();
            break;
        case UIMode::ERROR:
            renderError();
            break;
    }
    
    _backend->display();
}

GameState LobbyState::getNextState() const {
    return _next_state;
}

void LobbyState::setupCallbacks() {
    // Callback: Room list received
    _client_hub->setRoomListCallback([this](const std::vector<RoomInfo>& rooms) {
        std::cout << "[LobbyState] Received " << rooms.size() << " rooms" << std::endl;
        _available_rooms = rooms;
        _selected_index = 0;
        _ui_mode = UIMode::ROOM_LIST;
    });
    
    // Callback: Room created
    _client_hub->setRoomCreatedCallback([this](uint32_t roomId, uint16_t port) {
        std::cout << "[LobbyState] Room created: " << roomId << " on port " << port << std::endl;
        _selected_room_id = roomId;
        _selected_room_port = port;
        _should_join_room = true;
        // Don't change _next_state here - let main.cpp handle the transition
    });
    
    // Callback: Room joined
    _client_hub->setRoomJoinedCallback([this](uint32_t roomId, uint16_t port) {
        std::cout << "[LobbyState] Joined room: " << roomId << " on port " << port << std::endl;
        _selected_room_id = roomId;
        _selected_room_port = port;
        _should_join_room = true;
        // Don't change _next_state here - let main.cpp handle the transition
    });
    
    // Callback: Error
    _client_hub->setErrorCallback([this](const std::string& error) {
        std::cerr << "[LobbyState] Error: " << error << std::endl;
        _error_message = error;
        _ui_mode = UIMode::ERROR;
    });
}

void LobbyState::handleKeyPress(int key) {
    if (_ui_mode == UIMode::CREATE_ROOM) {
        if (key == 27) { // ESC
            _ui_mode = UIMode::ROOM_LIST;
            _create_room_input.clear();
        } else if (key == 13) { // ENTER
            if (!_create_room_input.empty()) {
                createRoom();
            }
        } else if (key == 8 && !_create_room_input.empty()) { // BACKSPACE
            _create_room_input.pop_back();
        }
        return;
    }
    
    if (_ui_mode == UIMode::ROOM_LIST) {
        std::cout << "[LobbyState] handleKeyPress in ROOM_LIST mode, key=" << key 
                  << " rooms=" << _available_rooms.size() 
                  << " selectedIdx=" << _selected_index << std::endl;
        
        if (key == 72 && _selected_index > 0) { // UP
            _selected_index--;
        } else if (key == 80 && _selected_index < static_cast<int>(_available_rooms.size()) - 1) { // DOWN
            _selected_index++;
        } else if (key == 13 && !_available_rooms.empty()) { // ENTER
            std::cout << "[LobbyState] ENTER pressed with rooms available" << std::endl;
            const auto& room = _available_rooms[_selected_index];
            std::cout << "[LobbyState] Selected room: inGame=" << room.inGame 
                      << " currentPlayers=" << room.currentPlayers 
                      << " maxPlayers=" << room.maxPlayers << std::endl;
            
            // Check if room is full
            if (room.currentPlayers >= room.maxPlayers) {
                std::cout << "[LobbyState] Room is full!" << std::endl;
                _error_message = "Room is full!";
                _ui_mode = UIMode::ERROR;
            }
            // Check if there are enough players (minimum 2 to start)
            else if (room.currentPlayers < 2) {
                std::cout << "[LobbyState] Not enough players! Need at least 2 players." << std::endl;
                _error_message = "Waiting for players... (Need 2+ to start)";
                _ui_mode = UIMode::ERROR;
            }
            // All conditions met, join the room
            else {
                std::cout << "[LobbyState] Joining room " << room.roomId << std::endl;
                joinRoom(room.roomId);
            }
        } else if (key == 67 || key == 99) { // 'C' or 'c'
            _ui_mode = UIMode::CREATE_ROOM;
            _create_room_input.clear();
        } else if (key == 82 || key == 114) { // 'R' or 'r'
            requestRoomList();
        }
    }
    
    if (_ui_mode == UIMode::ERROR && key == 13) {
        _ui_mode = UIMode::ROOM_LIST;
    }
}

void LobbyState::handleTextInput(char character) {
    if (_ui_mode == UIMode::CREATE_ROOM && _create_room_input.length() < 20) {
        if ((character >= 'A' && character <= 'Z') ||
            (character >= 'a' && character <= 'z') ||
            (character >= '0' && character <= '9') ||
            character == ' ' || character == '_') {
            _create_room_input += character;
        }
    }
}

void LobbyState::requestRoomList() {
    std::cout << "[LobbyState] Requesting room list..." << std::endl;
    _client_hub->requestRoomList();
    _last_refresh = std::chrono::steady_clock::now();
}

void LobbyState::createRoom() {
    std::cout << "[LobbyState] Creating room: " << _create_room_input << std::endl;
    _client_hub->createRoom(_create_room_input);
    _ui_mode = UIMode::LOADING;
}

void LobbyState::joinRoom(uint32_t roomId) {
    std::cout << "[LobbyState] Joining room: " << roomId << std::endl;
    _client_hub->joinRoom(roomId);
    _ui_mode = UIMode::LOADING;
}

void LobbyState::renderRoomList() {
    if (!_backend || !_font) return;
    
    component::Color gray = {200, 200, 200, 255};
    component::Color yellow = {255, 255, 100, 255};
    component::Color white = {255, 255, 255, 255};
    
    _backend->drawText(_font, "Press UP/DOWN, ENTER to join, C to create, R to refresh", 
                      200, 100, gray, 0.0f, 1.0f, 1.0f);
    
    if (_available_rooms.empty()) {
        _backend->drawText(_font, "No rooms available. Press C to create one!", 
                          250, 300, yellow, 0.0f, 1.0f, 1.0f);
        return;
    }
    
    // Header
    _backend->drawText(_font, "ROOM NAME", 100, 180, white, 0.0f, 1.0f, 1.0f);
    _backend->drawText(_font, "PLAYERS", 500, 180, white, 0.0f, 1.0f, 1.0f);
    _backend->drawText(_font, "STATUS", 650, 180, white, 0.0f, 1.0f, 1.0f);
    
    // Rooms
    int y = 220;
    for (size_t i = 0; i < _available_rooms.size(); i++) {
        const auto& room = _available_rooms[i];
        
        component::Color color = (i == static_cast<size_t>(_selected_index)) 
                      ? component::Color{255, 255, 0, 255} 
                      : component::Color{255, 255, 255, 255};
        
        _backend->drawText(_font, room.roomName, 100, y, color, 0.0f, 1.0f, 1.0f);
        
        std::string players = std::to_string(room.currentPlayers) + "/" 
                            + std::to_string(room.maxPlayers);
        _backend->drawText(_font, players, 500, y, color, 0.0f, 1.0f, 1.0f);
        
        std::string status = room.inGame ? "In Game" : "Waiting";
        component::Color statusColor = room.inGame ? component::Color{255, 100, 100, 255} : component::Color{100, 255, 100, 255};
        _backend->drawText(_font, status, 650, y, statusColor, 0.0f, 1.0f, 1.0f);
        
        y += 40;
    }
}

void LobbyState::renderCreateRoomDialog() {
    if (!_backend || !_font) return;
    
    component::Color white = {255, 255, 255, 255};
    component::Color gray = {200, 200, 200, 255};
    component::Color lightGray = {150, 150, 150, 255};
    
    _backend->drawText(_font, "CREATE ROOM", 350, 220, white, 0.0f, 1.0f, 1.0f);
    _backend->drawText(_font, "Room Name:", 200, 280, gray, 0.0f, 1.0f, 1.0f);
    _backend->drawText(_font, _create_room_input + "_", 200, 320, white, 0.0f, 1.0f, 1.0f);
    _backend->drawText(_font, "Press ENTER to create, ESC to cancel", 
                      250, 380, lightGray, 0.0f, 1.0f, 1.0f);
}

void LobbyState::renderLoading() {
    if (!_backend || !_font) return;
    component::Color white = {255, 255, 255, 255};
    _backend->drawText(_font, "Loading...", 400, 300, white, 0.0f, 1.0f, 1.0f);
}

void LobbyState::renderError() {
    if (!_backend || !_font) return;
    component::Color red = {255, 100, 100, 255};
    component::Color white = {255, 255, 255, 255};
    component::Color gray = {200, 200, 200, 255};
    
    _backend->drawText(_font, "ERROR", 400, 250, red, 0.0f, 1.0f, 1.0f);
    _backend->drawText(_font, _error_message, 350, 320, white, 0.0f, 1.0f, 1.0f);
    _backend->drawText(_font, "Press ENTER to continue", 350, 380, gray, 0.0f, 1.0f, 1.0f);
}