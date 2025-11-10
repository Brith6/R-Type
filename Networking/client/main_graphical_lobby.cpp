/*
** EPITECH PROJECT, 2025
** Networking [WSL: Ubuntu]
** File description:
** Client with Graphical Lobby
*/

#include <iostream>
#include <boost/asio.hpp>
#include <thread>
#include "ClientHub.hpp"
#include "ClientRoom.hpp"
#include "../../GameEngine/Graphic/back_lib/SFMLGraphicsBackend.hpp"
#include "../../RType-Game/Packets/LobbyPacket.hpp"

class GraphicalLobbyClient {
public:
    GraphicalLobbyClient(boost::asio::io_context& io_context, const std::string& host, unsigned short port)
        : _io_context(io_context), _hub(io_context), _host(host), _port(port),
          _room_id(0), _game_port(0), _player_count(0), _can_start(false) {
        
        // Create graphical backend
        _backend = new graphics::SFMLGraphicsBackend();
        _backend->init(800, 600, "R-Type Lobby");
        _font = _backend->loadFont("Assets/arial/ARIAL.TTF", 24);
    }

    ~GraphicalLobbyClient() {
        if (_backend) delete _backend;
    }

    bool start() {
        // Setup callbacks
        _hub.setLoginCallback([this](bool success, const std::string& message) {
            if (success) {
                std::cout << "[LOBBY] Login successful" << std::endl;
                _hub.requestRoomList();
            }
        });

        _hub.setRoomCreatedCallback([this](uint32_t roomId, uint16_t port) {
            std::cout << "[LOBBY] Room created: " << roomId << " port: " << port << std::endl;
            _room_id = roomId;
            _game_port = port;
            _player_count = 1;
        });

        // Connect and login
        if (!_hub.connect(_host, _port)) {
            return false;
        }
        _hub.login("Player", "password");
        
        return true;
    }

    void run() {
        bool running = true;
        auto last_update = std::chrono::steady_clock::now();
        
        while (running && !_backend->shouldClose()) {
            // Poll network
            _io_context.poll();
            _hub.update();
            
            // Handle input
            auto events = _backend->pollEvents();
            for (const auto& event : events) {
                if (event.type == graphics::EventType::KeyPressed) {
                    if (event.key.code == 36 && _can_start) { // Enter key
                        running = false; // Start game
                    }
                }
            }
            
            // Update player count periodically
            auto now = std::chrono::steady_clock::now();
            if (std::chrono::duration_cast<std::chrono::seconds>(now - last_update).count() >= 2) {
                _hub.requestRoomList();
                last_update = now;
            }
            
            // Render
            _backend->clear(20, 20, 40);
            renderLobby();
            _backend->display();
            
            std::this_thread::sleep_for(std::chrono::milliseconds(16));
        }
        
        // Launch game if we have enough players
        if (_can_start) {
            launchGame();
        }
    }

private:
    void renderLobby() {
        // Title
        _backend->drawText("R-TYPE LOBBY", 250, 50, _font, 255, 255, 255);
        
        // Room info
        std::string roomText = "Room ID: " + std::to_string(_room_id);
        _backend->drawText(roomText.c_str(), 50, 150, _font, 200, 200, 200);
        
        // Player count
        std::string playerText = "Players: " + std::to_string(_player_count) + "/4";
        _backend->drawText(playerText.c_str(), 50, 200, _font, 200, 200, 200);
        
        // Status
        if (_player_count < 2) {
            _backend->drawText("Waiting for players...", 50, 300, _font, 255, 200, 100);
            _can_start = false;
        } else {
            _backend->drawText("Ready to start!", 50, 300, _font, 100, 255, 100);
            _backend->drawText("Press ENTER to begin", 50, 350, _font, 255, 255, 255);
            _can_start = true;
        }
    }

    void launchGame() {
        std::cout << "[LOBBY] Launching game..." << std::endl;
        
        // Close lobby window
        delete _backend;
        _backend = nullptr;
        
        // Launch game
        boost::asio::io_context game_io;
        auto guard = boost::asio::make_work_guard(game_io);
        
        ClientRoom client_room(game_io, _host, _game_port);
        
        std::thread net_thread([&game_io]() {
            game_io.run();
        });
        
        client_room.run();
        
        game_io.stop();
        if (net_thread.joinable())
            net_thread.join();
    }

    boost::asio::io_context& _io_context;
    ClientHub _hub;
    std::string _host;
    unsigned short _port;
    uint32_t _room_id;
    uint16_t _game_port;
    int _player_count;
    bool _can_start;
    
    graphics::SFMLGraphicsBackend* _backend;
    void* _font;
};

int main(int ac, char** av) {
    if (ac != 3) {
        std::cerr << "Usage: ./r-type_client <ip> <port>" << std::endl;
        return 84;
    }

    try {
        boost::asio::io_context io_context;
        unsigned short port = static_cast<unsigned short>(std::atoi(av[2]));
        
        GraphicalLobbyClient client(io_context, av[1], port);
        
        if (!client.start()) {
            return 84;
        }
        
        client.run();
        
    } catch (std::exception& e) {
        std::cerr << "Exception : " << e.what() << std::endl;
        return 84;
    }

    return 0;
}
