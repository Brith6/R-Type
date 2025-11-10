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

ClientRoom::ClientRoom(boost::asio::io_context &io_context, const std::string &host, int port) :
    _socket(io_context, boost::asio::ip::udp::endpoint(boost::asio::ip::udp::v4(), 0)),
    _server_endpoint(boost::asio::ip::make_address(host), static_cast<unsigned short>(port)),
    _send_timer(io_context)
    {
    _next_ping_id = 1;
    _current_rtt = 0.0f;
    _last_ping_time = std::chrono::steady_clock::now();
    _last_pong_time = std::chrono::steady_clock::now();
    
    std::cout << "[ClientRoom] Constructor started..." << std::endl;
    
    // Load SFML backend
    std::cout << "[ClientRoom] Loading SFML backend..." << std::endl;
    void* backendHandle = dlopen("./LibEngine/Backends/sfml_backend.so", RTLD_NOW | RTLD_GLOBAL);
    if (!backendHandle) {
        std::cerr << "[ClientRoom] Backend load FAILED: " << dlerror() << std::endl;
        throw std::runtime_error(std::string("Backend load failed: ") + dlerror());
    }
    std::cout << "[ClientRoom] Backend loaded successfully" << std::endl;

    // Get create_backend function
    std::cout << "[ClientRoom] Looking for create_backend symbol..." << std::endl;
    typedef graphics::IGraphicsBackend* (*CreateBackendFunc)();
    auto create_backend = (CreateBackendFunc)dlsym(backendHandle, "create_backend");
    if (!create_backend) {
        std::cerr << "[ClientRoom] create_backend symbol NOT FOUND" << std::endl;
        dlclose(backendHandle);
        throw std::runtime_error("create_backend function not found");
    }
    std::cout << "[ClientRoom] create_backend symbol found" << std::endl;

    // Create backend instance
    std::cout << "[ClientRoom] Creating backend instance..." << std::endl;
    _backend = create_backend();
    if (!_backend) {
        std::cerr << "[ClientRoom] Backend creation FAILED (returned nullptr)" << std::endl;
        dlclose(backendHandle);
        throw std::runtime_error("Failed to create graphics backend");
    }
    std::cout << "[ClientRoom] Backend instance created: " << _backend << std::endl;

    // Diagnostic: print local socket endpoint so we can see the ephemeral port used
    try {
        boost::asio::ip::udp::endpoint local_ep = _socket.local_endpoint();
        std::cout << "[CLIENT ROOM] Local socket endpoint: " << local_ep << std::endl;
        std::cout << "[CLIENT ROOM] Server endpoint: " << _server_endpoint << std::endl;
    } catch (const std::exception &e) {
        std::cerr << "[CLIENT ROOM] Failed to get local endpoint: " << e.what() << std::endl;
    }

    // Create the game instance but DON'T call start() yet
    // start() will be called in run() method
    std::cout << "[ClientRoom] Creating RTypeGame instance..." << std::endl;
    _instance_game = std::make_unique<RTypeGame>(_backend);
    std::cout << "[ClientRoom] RTypeGame created" << std::endl;
    
    // *** Enable network mode BEFORE calling start() ***
    // This ensures the game won't create menu state
    // Game will activate (process inputs) only when START_GAME is received
    std::cout << "[ClientRoom] Enabling network mode..." << std::endl;
    RTypeGame* game = dynamic_cast<RTypeGame*>(_instance_game.get());
    if (game) {
        game->enableNetworkMode(true);
        std::cout << "[ClientRoom] Network mode enabled" << std::endl;
    } else {
        std::cerr << "[ClientRoom] WARNING: Failed to cast to RTypeGame" << std::endl;
    }
    
    std::cout << "[CLIENT ROOM] Network mode enabled, waiting for START_GAME packet..." << std::endl;
    
    // Démarrer les deux boucles (réception et envoi) de manière indépendante
    std::cout << "[ClientRoom] Starting receive/send loops..." << std::endl;
    start_receive();
    start_send();
    
    std::cout << "[ClientRoom] Constructor completed successfully!" << std::endl;
    
    // *** DON'T send INPUT yet! ***
    // We'll send READY packet instead, from main_game.cpp
    // Server will create player entity when it receives READY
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

    // Initialize the game (sets up states, enters PLAYING state directly)
    std::cout << "[CLIENT ROOM] Starting game..." << std::endl;
    game->start();
    
    // Déléguer à RTypeGame::run() qui contient la boucle principale.
    std::cout << "[CLIENT ROOM] Entering game loop..." << std::endl;
    game->run();
    
    std::cout << "[CLIENT ROOM] Game loop ended, cleaning up..." << std::endl;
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
        
        // Réduire les logs PING (afficher seulement tous les 5 PINGs)
        if (ping->pingId % 5 == 0) {
            std::cout << "[CLIENT] Sent PING #" << ping->pingId << std::endl;
        }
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
                
                // Réduire les logs PONG (afficher seulement tous les 5)
                if (pong->pingId % 5 == 0) {
                    std::cout << "[CLIENT] PONG received #" << pong->pingId 
                              << " - RTT: " << _current_rtt << " ms" << std::endl;
                }
                
                _pending_pings.erase(it);
                    // Mark last pong time for connectivity monitoring
                    _last_pong_time = std::chrono::steady_clock::now();
            }
        }
    } else if (packet->getType() == PacketType::START_GAME) {
        // LE SERVEUR A ENVOYÉ LE SIGNAL DE DÉMARRAGE !
        auto startPkt = std::dynamic_pointer_cast<StartGamePacket>(packet);
        if (startPkt) {
            std::cout << "[CLIENT] *** RECEIVED START_GAME from server - Game starting with " 
                      << static_cast<int>(startPkt->playerCount) << " players! ***" << std::endl;
            
            // Activer l'envoi des inputs dans RTypeGame
            RTypeGame* game = nullptr;
            if (_instance_game) {
                game = dynamic_cast<RTypeGame*>(_instance_game.get());
            }
            if (game) {
                // *** Activer l'envoi des inputs (game_started = true) ***
                game->setGameStarted(true);
                std::cout << "[CLIENT] Game is now ACTIVE - sending inputs enabled" << std::endl;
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

void ClientRoom::sendInitialInput()
{
    // Send an initial INPUT packet (with all flags=false) so the server 
    // knows we exist and creates our player entity
    InputPacket inputPkt;  // Default constructor: all inputs = false
    auto data = _manager.buildPacket(inputPkt);  // Use PacketsManager to build the packet properly
    
    boost::system::error_code ec;
    _socket.send_to(boost::asio::buffer(data), _server_endpoint, 0, ec);
    
    if (ec) {
        std::cerr << "[CLIENT ROOM] Failed to send initial INPUT: " << ec.message() << std::endl;
    } else {
        std::cout << "[CLIENT ROOM] Sent initial INPUT packet to announce presence" << std::endl;
    }
}

void ClientRoom::sendReady()
{
    // Envoie un packet READY au serveur pour signaler qu'on est prêt à démarrer
    ReadyPacket readyPkt(0, true);  // playerId sera ignoré côté serveur (détecté par endpoint)
    auto data = _manager.buildPacket(readyPkt);
    
    boost::system::error_code ec;
    _socket.send_to(boost::asio::buffer(data), _server_endpoint, 0, ec);
    
    if (ec) {
        std::cerr << "[CLIENT ROOM] Failed to send READY: " << ec.message() << std::endl;
    } else {
        std::cout << "[CLIENT] *** Sent READY packet to server - waiting for other players... ***" << std::endl;
    }
}
