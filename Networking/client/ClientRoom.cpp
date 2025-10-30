/*
** EPITECH PROJECT, 2025
** Networking [WSL: Ubuntu]
** File description:
** ClientRoom
*/

#include "ClientRoom.hpp"
#include <thread>
#include <chrono>
#include <memory>

ClientRoom::ClientRoom(boost::asio::io_context &io_context, const std::string &host, short port) :
    _socket(io_context, boost::asio::ip::udp::endpoint(boost::asio::ip::udp::v4(), 0)),
    _server_endpoint(boost::asio::ip::make_address(host), port),
    _send_timer(io_context)
    {
    _next_ping_id = 1;
    _current_rtt = 0.0f;
    _last_ping_time = std::chrono::steady_clock::now();
    _last_pong_time = std::chrono::steady_clock::now();
    // Load SFML backend
    void* backendHandle = dlopen("./LibEngine/Backends/sfml_backend.so", RTLD_NOW | RTLD_GLOBAL);
    if (!backendHandle) {
        throw std::runtime_error(std::string("Backend load failed: ") + dlerror());
    }

    // Get create_backend function
    typedef graphics::IGraphicsBackend* (*CreateBackendFunc)();
    auto create_backend = (CreateBackendFunc)dlsym(backendHandle, "create_backend");
    if (!create_backend) {
        dlclose(backendHandle);
        throw std::runtime_error("create_backend function not found");
    }

    // Create backend instance
    _backend = create_backend();
    if (!_backend) {
        dlclose(backendHandle);
        throw std::runtime_error("Failed to create graphics backend");
    }

    // Diagnostic: print local socket endpoint so we can see the ephemeral port used
    try {
        boost::asio::ip::udp::endpoint local_ep = _socket.local_endpoint();
        std::cout << "[CLIENT ROOM] Local socket endpoint: " << local_ep << std::endl;
        std::cout << "[CLIENT ROOM] Server endpoint: " << _server_endpoint << std::endl;
    } catch (const std::exception &e) {
        std::cerr << "[CLIENT ROOM] Failed to get local endpoint: " << e.what() << std::endl;
    }

    // Create and start the game
    _instance_game = std::make_unique<RTypeGame>(_backend);
    _instance_game->start();
    // Démarrer les deux boucles (réception et envoi) de manière indépendante
    start_receive();
    start_send();
}

ClientRoom::~ClientRoom()
{
    _send_timer.cancel();
    if (_socket.is_open()) {
        _socket.close();
    }
}

void ClientRoom::start_receive()
{
    auto recv_endpoint = std::make_shared<boost::asio::ip::udp::endpoint>();
    _socket.async_receive_from(
        boost::asio::buffer(_recv_buffer), *recv_endpoint,
        [this, recv_endpoint](std::error_code ec, std::size_t bytes_recvd) {
            if (!ec && bytes_recvd > 0) {
                // Only pass the actually received bytes to the parser to avoid trailing padding
                std::vector<uint8_t> data(_recv_buffer.begin(), _recv_buffer.begin() + bytes_recvd);
                auto packet_unique = _manager.parsePacket(data);
                if (!packet_unique) {
                    std::cout << "[CLIENT ROOM]: Invalid or incomplete packet. raw_size=" << data.size() << std::endl;
                } else {
                    // Convertir unique_ptr en shared_ptr
                    auto packet_shared = std::shared_ptr<IPacket>(packet_unique.release());
                    process_packet(packet_shared);
                }
            }
            // Quoi qu'il arrive (succès ou erreur), on se remet en écoute
            start_receive();
        });
}

void ClientRoom::start_send()
{
    sendPing();

    auto packets = _instance_game->getData();

    // Envoyer tous les paquets en attente
    for (auto &p : packets) {
        if (p) { // S'assurer que le pointeur n'est pas nul
            auto data = _manager.buildPacket(*p);
            // Utiliser send_to synchrone est acceptable ici car rapide et non bloquant pour le jeu
            boost::system::error_code ec;
            _socket.send_to(boost::asio::buffer(data), _server_endpoint, 0, ec);
            if (ec) {
                std::cerr << "[CLIENT ROOM] Send error: " << ec.message() << std::endl;
            }
            // Libérer la mémoire allouée par RTypeGame::getData()
            delete p;
        }
    }
    packets.clear();

    // Check connectivity: if we haven't received a PONG for a while, consider disconnected
    const auto now = std::chrono::steady_clock::now();
    const auto ms_since_pong = std::chrono::duration_cast<std::chrono::milliseconds>(now - _last_pong_time).count();
    const int DISCONNECT_TIMEOUT_MS = 6000; // 6 seconds (3 ping intervals)
    if (ms_since_pong > DISCONNECT_TIMEOUT_MS) {
        std::cerr << "[CLIENT ROOM] No PONG received for " << ms_since_pong << " ms. Assuming server disconnected." << std::endl;
        // Disable network mode so game stops applying server state
        if (_instance_game) {
            RTypeGame* game = dynamic_cast<RTypeGame*>(_instance_game.get());
            if (game) {
                game->enableNetworkMode(false);
                // Stop the game loop to prevent continued local simulation
                game->stop();
            }
        }
        return; // Do not reschedule sends
    }

    // Programmer le prochain envoi dans 16 millisecondes (~60 FPS)
    _send_timer.expires_at(std::chrono::steady_clock::now() + std::chrono::milliseconds(16));
    _send_timer.async_wait([this](const boost::system::error_code& ec) {
        // Ne relancer que si le timer n'a pas été annulé (ex: par le destructeur)
        if (!ec) {
            start_send();
        }
    });
}

void ClientRoom::run()
{
    RTypeGame* game = nullptr;
    if (_instance_game) {
        game = dynamic_cast<RTypeGame*>(_instance_game.get());
    }

    if (!game)
        return;

    // Déléguer à RTypeGame::run() qui contient la boucle principale.
    game->run();
}

void ClientRoom::sendPing()
{
    auto now = std::chrono::steady_clock::now();
    auto elapsed = std::chrono::duration_cast<std::chrono::milliseconds>(
        now - _last_ping_time
    ).count();
    
    // Envoyer un PING toutes les 2 secondes
    if (elapsed >= 2000) {
        auto ping = std::make_shared<PingPacket>();
        ping->pingId = _next_ping_id++;
        ping->timestamp = std::chrono::duration_cast<std::chrono::microseconds>(
            now.time_since_epoch()
        ).count();
        
        _pending_pings[ping->pingId] = now;
        
        auto data = _manager.buildPacket(*ping);
        boost::system::error_code ec;
        _socket.send_to(boost::asio::buffer(data), _server_endpoint, 0, ec);
        if (ec) {
            std::cerr << "[CLIENT ROOM] Ping send error: " << ec.message() << std::endl;
        }
        
        _last_ping_time = now;
        
        std::cout << "[CLIENT] Sent PING #" << ping->pingId << std::endl;
    }
}

void ClientRoom::process_packet(std::shared_ptr<IPacket> packet)
{
    if (packet->getType() == PacketType::PONG) {
        auto pong = std::dynamic_pointer_cast<PongPacket>(packet);
        
        if (pong) {
            auto it = _pending_pings.find(pong->pingId);
            if (it != _pending_pings.end()) {
                auto now = std::chrono::steady_clock::now();
                auto rtt = std::chrono::duration_cast<std::chrono::microseconds>(
                    now - it->second
                ).count();
                
                _current_rtt = rtt / 1000.0f;  // Convertir en ms
                
                std::cout << "[CLIENT] PONG received #" << pong->pingId 
                          << " - RTT: " << _current_rtt << " ms" << std::endl;
                
                _pending_pings.erase(it);
                    // Mark last pong time for connectivity monitoring
                    _last_pong_time = std::chrono::steady_clock::now();
            }
        }
    } else if (packet->getType() == PacketType::GAME_STATE) {
        // Prefer apply immediately to the game when possible (network mode)
        RTypeGame* game = nullptr;
        if (_instance_game) {
            game = dynamic_cast<RTypeGame*>(_instance_game.get());
        }

        // Try shared_ptr cast first
        auto gameStatePtr = std::dynamic_pointer_cast<GameStatePacket>(packet);
        if (game && gameStatePtr) {
            // Enable network mode and apply state directly
            game->enableNetworkMode(true);
            game->applyGameState(*gameStatePtr);
        } else if (gameStatePtr) {
            // Fallback: push into instance via setData (keeps ownership semantics)
            auto game_state_copy = new GameStatePacket(*gameStatePtr);
            _instance_game->setData({game_state_copy});
        }
    }
}
