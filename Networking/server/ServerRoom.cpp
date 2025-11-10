/*
** EPITECH PROJECT, 2025
** Rebirth [WSL: Ubuntu]
** File description:
** ServerRoom
*/

#include "ServerRoom.hpp"
#include <chrono>
#include "../../RType-Game/Packets/PongPacket.hpp"
#include "../../RType-Game/Packets/PingPacket.hpp"
#include "../../RType-Game/Packets/ReadyPacket.hpp"
#include "../../RType-Game/Packets/StartGamePacket.hpp"

ServerRoom::ServerRoom(std::size_t idx, boost::asio::io_context &io, short port, std::size_t worker_threads) :
    Spawn(),
    _io(io),
    _pool(worker_threads),
    _socket(io, boost::asio::ip::udp::endpoint(boost::asio::ip::udp::v4(), port)),
    _strand(boost::asio::make_strand(io))
{
    // CREATE GAME SERVER (headless)
    _game = std::make_unique<GameServer>();
    std::cout << "[SERVER_ROOM] GameServer initialized" << std::endl;
    _roomIndex = idx;
    boost::asio::ip::udp::endpoint local_endpoint = _socket.local_endpoint();
    std::cout << " -> [SERVER ROOM]["<< _roomIndex << "]: Creation (port = " << local_endpoint.port() << ")." << std::endl;
    _port = local_endpoint.port();
    _buffer.resize(65536); // Allocate 64KB buffer for UDP packets
    
    // *** RESERVE SPACE FOR MAX 4 CLIENTS ***
    _clients.resize(4);  // Initialize with 4 empty slots (std::nullopt)
    
    // Note: Rx() will be called from start() method after shared_ptr is created
    // Start game/server loop thread
    startLoop();
    return;
}

ServerRoom::~ServerRoom()
{
    std::cout << " -> [SERVER ROOM]["<< _roomIndex << "]: Destruction." << std::endl;
    stopLoop();
    return;
}

void ServerRoom::start()
{
    // Now that the ServerRoom is managed by a shared_ptr, we can safely call Rx()
    // which uses shared_from_this()
    Rx();
}

void ServerRoom::AddClient(boost::asio::ip::udp::endpoint ep_client)
{
    // Find first free slot or append a new one
    std::size_t idx = 0;
    for (; idx < _clients.size(); ++idx) {
        if (!_clients[idx].has_value()) {
            break;
        }
    }
    if (idx < _clients.size()) {
        _clients[idx] = ep_client;
    } else {
        _clients.push_back(ep_client);
    }
    // Create player entity for this client index if game server exists
    if (_game) {
        std::uint8_t playerId = static_cast<std::uint8_t>(idx);
        _game->createPlayer(playerId);
        std::cout << "[SERVER] Client " << ep_client << " assigned player ID "
                  << static_cast<int>(playerId) << " with entity created" << std::endl;
    }
    // Recompute start condition
    std::size_t connected = 0;
    for (auto &c : _clients) if (c.has_value()) connected++;
    if (!_started && connected >= _minPlayers) {
        _started = true;
        std::cout << "[SERVER ROOM] Game starting (" << connected << "/" << _minPlayers << ")" << std::endl;
    }
    return;
}

void ServerRoom::RemoveSpecificClient(std::size_t idx)
{
    if (_clients.size() > idx) {
        _clients[idx].reset();
        if (_game) {
            _game->removePlayer(static_cast<std::uint8_t>(idx));
            std::cout << "[SERVER] Player " << idx << " removed" << std::endl;
        }
        // If players drop below the threshold, pause the game again
        std::size_t connected = 0;
        for (auto &c : _clients) if (c.has_value()) connected++;
        if (connected < _minPlayers) {
            if (_started)
                std::cout << "[SERVER ROOM] Game paused, waiting for players (" << connected << "/" << _minPlayers << ")" << std::endl;
            _started = false;
        }
    }
    return;
}

void ServerRoom::RemoveAllClient()
{
    for (auto &client : _clients) {
        this->_idx--;
        client.reset();
    }
}

unsigned short ServerRoom::getPort() const
{
    return _port;
}

void ServerRoom::process_packet(std::vector<u_int8_t> data, boost::asio::ip::udp::endpoint client_ep)
{
    //std::cout << "[SERVER ROOM]: Read Packet." << std::endl;

    // Diagnostic: print incoming endpoint and current client table
    try {
        std::cout << "[SERVER ROOM] Incoming packet from " << client_ep << " (raw_size=" << data.size() << ")" << std::endl;
        std::cout << "[SERVER ROOM] Known clients:";
        for (std::size_t i = 0; i < _clients.size(); ++i) {
            if (_clients[i].has_value())
                std::cout << " [" << i << "]=" << _clients[i].value();
            else
                std::cout << " [" << i << "]=<empty>";
        }
        std::cout << std::endl;
    } catch (...) {
        // never crash because of diagnostic logging
    }

    auto packet = _manager.parsePacket(data);
    if (!packet) {
        // Include raw payload size and first byte to help diagnose malformed packets
        std::cerr << "[SERVER ROOM]: Invalid or incomplete packet. raw_size=" << data.size();
        if (!data.empty()) {
            std::cerr << " first=0x" << std::hex << static_cast<int>(data[0]) << std::dec;
        }
        std::cerr << std::endl;
        return;
    }
    if (packet->getType() == PacketType::INPUT) {
        auto inputPkt = static_cast<InputPacket*>(packet.get());
        
        // === DEBUG: Log INPUT packet reception ===
        std::cout << "[SERVER_RX] Received INPUT packet from " << client_ep 
                  << " seq=" << inputPkt->sequence
                  << " up=" << inputPkt->moveUp
                  << " down=" << inputPkt->moveDown
                  << " left=" << inputPkt->moveLeft
                  << " right=" << inputPkt->moveRight
                  << " shoot=" << inputPkt->shoot << std::endl;
        
        // Find or assign playerId by endpoint (server-authoritative mapping)
        std::optional<std::size_t> foundIdx;
        for (std::size_t i = 0; i < _clients.size(); ++i) {
            if (_clients[i].has_value() && _clients[i].value() == client_ep) {
                foundIdx = i;
                break;
            }
        }
        if (!foundIdx.has_value()) {
            // New client endpoint: assign a slot and create player
            AddClient(client_ep);
            // Re-scan to retrieve actual assigned index (handles reuse of free slots)
            for (std::size_t i = 0; i < _clients.size(); ++i) {
                if (_clients[i].has_value() && _clients[i].value() == client_ep) {
                    foundIdx = i;
                    break;
                }
            }
        }
        uint8_t playerId = static_cast<uint8_t>(foundIdx.value());

        // === SEQUENCE NUMBER VALIDATION ===
        auto now = std::chrono::steady_clock::now();
        auto& clientInfo = _clientsInfo[playerId];
        clientInfo.endpoint = client_ep;
        clientInfo.lastHeartbeat = now;

        // Check for duplicates or out-of-order packets
        if (inputPkt->sequence != 0) { // Skip validation for sequence 0 (first packet)
            if (inputPkt->sequence <= clientInfo.lastSequenceNumber) {
                if (inputPkt->sequence == clientInfo.lastSequenceNumber) {
                    clientInfo.duplicateCount++;
                    std::cout << "[SERVER] WARNING: Duplicate packet from player " 
                              << static_cast<int>(playerId) << " seq=" << inputPkt->sequence 
                              << " (total duplicates: " << clientInfo.duplicateCount << ")" << std::endl;
                } else {
                    clientInfo.outOfOrderCount++;
                    std::cout << "[SERVER] WARNING: Out-of-order packet from player " 
                              << static_cast<int>(playerId) << " seq=" << inputPkt->sequence 
                              << " (expected > " << clientInfo.lastSequenceNumber << ")" 
                              << " (total OoO: " << clientInfo.outOfOrderCount << ")" << std::endl;
                }
                // Discard duplicate/old packets
                return;
            }
            
            // Check for packet loss (gap in sequence numbers)
            uint32_t gap = inputPkt->sequence - clientInfo.lastSequenceNumber;
            if (gap > 1) {
                std::cout << "[SERVER] INFO: Packet loss detected for player " 
                          << static_cast<int>(playerId) << " - missed " << (gap - 1) 
                          << " packets (last=" << clientInfo.lastSequenceNumber 
                          << " current=" << inputPkt->sequence << ")" << std::endl;
            }
        }
        
        clientInfo.lastSequenceNumber = inputPkt->sequence;

        // Ensure player exists in GameServer (create-on-demand safeguard)
        if (_game && !_game->hasPlayer(playerId)) {
            _game->createPlayer(playerId);
            std::cout << "[SERVER] Late-create player mapping for endpoint "
                      << client_ep << " -> playerId " << static_cast<int>(playerId) << std::endl;
        }

        // Forward to GameServer
        if (_game) {
            std::uint8_t flags = 0;
            flags |= (inputPkt->moveUp ? 0x01 : 0);
            flags |= (inputPkt->moveDown ? 0x02 : 0);
            flags |= (inputPkt->moveLeft ? 0x04 : 0);
            flags |= (inputPkt->moveRight ? 0x08 : 0);
            flags |= (inputPkt->shoot ? 0x10 : 0);
            _game->processPlayerInput(playerId, flags);
        }
        return;
    }

    // Reply to ping packets so clients know the server is alive
    if (packet->getType() == PacketType::PING) {
        try {
            auto pingPkt = static_cast<PingPacket*>(packet.get());
            
            // *** UPDATE HEARTBEAT FOR PING PACKETS ***
            // Find the client's playerId by endpoint
            std::optional<std::size_t> foundIdx;
            for (std::size_t i = 0; i < _clients.size(); ++i) {
                if (_clients[i].has_value() && _clients[i].value() == client_ep) {
                    foundIdx = i;
                    break;
                }
            }
            
            // Update lastHeartbeat to prevent timeout
            if (foundIdx.has_value()) {
                auto now = std::chrono::steady_clock::now();
                auto& clientInfo = _clientsInfo[static_cast<uint8_t>(foundIdx.value())];
                clientInfo.lastHeartbeat = now;
            }
            
            PongPacket pong;
            pong.pingId = pingPkt->pingId;
            pong.clientTimestamp = pingPkt->timestamp;
            pong.serverTimestamp = std::chrono::duration_cast<std::chrono::microseconds>(
                std::chrono::steady_clock::now().time_since_epoch()).count();

            auto buf = _manager.buildPacket(pong);
            auto buf_ptr = std::make_shared<std::vector<uint8_t>>(std::move(buf));
            
            // Réduire les logs PONG (afficher seulement tous les 10 PINGs)
            static std::unordered_map<std::string, uint32_t> pongCounter;
            std::string epKey = client_ep.address().to_string() + ":" + std::to_string(client_ep.port());
            if (++pongCounter[epKey] >= 10) {
                pongCounter[epKey] = 0;
                std::cout << "[SERVER] PONG #" << pingPkt->pingId << " to " << client_ep << std::endl;
            }
            
            _socket.async_send_to(
                boost::asio::buffer(*buf_ptr), client_ep,
                [buf_ptr, client_ep](const boost::system::error_code &err, std::size_t bytes_sent) {
                    if (err) {
                        std::cerr << "[SERVER ROOM] Failed to send PONG to " << client_ep << " : " << err.message() << std::endl;
                    }
                    // Pas de log de succès pour réduire le spam
                }
            );
        } catch (...) {
            // don't let diagnostics crash the server
        }
        return;
    }
    
    // Handle READY packets - client signals they're ready to start
    if (packet->getType() == PacketType::READY) {
        try {
            auto readyPkt = static_cast<ReadyPacket*>(packet.get());
            
            // Find player ID by endpoint, or register new client
            std::optional<std::size_t> foundIdx;
            for (std::size_t i = 0; i < _clients.size(); ++i) {
                if (_clients[i].has_value() && _clients[i].value() == client_ep) {
                    foundIdx = i;
                    break;
                }
            }
            
            // *** If client not found, register them now ***
            if (!foundIdx.has_value()) {
                // Find first empty slot
                for (std::size_t i = 0; i < _clients.size(); ++i) {
                    if (!_clients[i].has_value()) {
                        _clients[i] = client_ep;
                        foundIdx = i;
                        std::cout << "[SERVER] New client registered at slot " << i 
                                  << " (" << client_ep << ")" << std::endl;
                        break;
                    }
                }
                
                if (!foundIdx.has_value()) {
                    std::cerr << "[SERVER] READY packet but room is full!" << std::endl;
                    return;
                }
            }
            
            uint8_t playerId = static_cast<uint8_t>(foundIdx.value());
            auto& clientInfo = _clientsInfo[playerId];
            clientInfo.readyToStart = readyPkt->isReady;
            clientInfo.lastHeartbeat = std::chrono::steady_clock::now(); // Update heartbeat
            
            // *** CREATE PLAYER ENTITY when they signal READY ***
            if (readyPkt->isReady && !_game->hasPlayer(playerId)) {
                std::cout << "[SERVER] Creating player entity for ID " << static_cast<int>(playerId) << std::endl;
                auto entityId = _game->createPlayer(playerId);
                std::cout << "[SERVER] Player " << static_cast<int>(playerId) 
                          << " entity created: " << entityId << std::endl;
            }
            
            std::cout << "[SERVER] Player " << static_cast<int>(playerId) 
                      << " is " << (readyPkt->isReady ? "READY" : "NOT READY") << std::endl;
            
            // Check if ALL connected players are ready
            size_t connectedPlayers = 0;
            size_t readyPlayers = 0;
            for (size_t i = 0; i < _clients.size(); ++i) {
                if (_clients[i].has_value()) {
                    connectedPlayers++;
                    if (_clientsInfo[i].readyToStart) {
                        readyPlayers++;
                    }
                }
            }
            
            std::cout << "[SERVER] Ready status: " << readyPlayers << "/" << connectedPlayers 
                      << " players ready" << std::endl;
            
            // If ALL players are ready and we have minimum players, START THE GAME!
            if (connectedPlayers >= _minPlayers && readyPlayers == connectedPlayers) {
                std::cout << "[SERVER] *** ALL PLAYERS READY - STARTING GAME FOR EVERYONE! ***" << std::endl;
                
                // Create START_GAME packet
                StartGamePacket startPkt(static_cast<uint8_t>(connectedPlayers));
                auto buf = _manager.buildPacket(startPkt);
                auto buf_ptr = std::make_shared<std::vector<uint8_t>>(std::move(buf));
                
                // Send START_GAME to ALL connected clients
                for (size_t i = 0; i < _clients.size(); ++i) {
                    if (_clients[i].has_value()) {
                        auto ep = _clients[i].value();
                        _socket.async_send_to(
                            boost::asio::buffer(*buf_ptr), ep,
                            [buf_ptr, ep, i](const boost::system::error_code &err, std::size_t bytes_sent) {
                                if (err) {
                                    std::cerr << "[SERVER] Failed to send START_GAME to player " << i 
                                              << " : " << err.message() << std::endl;
                                } else {
                                    std::cout << "[SERVER] START_GAME sent to player " << i 
                                              << " (" << bytes_sent << " bytes)" << std::endl;
                                }
                            }
                        );
                    }
                }
                
                // Mark game as started
                _started = true;
                
                // Reset ready flags for next round (si besoin)
                for (auto& pair : _clientsInfo) {
                    pair.second.readyToStart = false;
                }
            }
        } catch (...) {
            std::cerr << "[SERVER] Error processing READY packet" << std::endl;
        }
        return;
    }
    
    return;
}

void ServerRoom::Rx()
{
    auto self = shared_from_this();

    _socket.async_receive_from(
        boost::asio::buffer(_buffer),
        _remote_endpoint,
        [this, self](boost::system::error_code errc, std::size_t bytes_recvd) {
            if (errc) {
                std::cout << "[SERVER ROOM]["<< _roomIndex << "]: Rx (" << errc.message() << ")." << std::endl;
            } else {
                _save_buffer = std::vector<uint8_t>(_buffer.begin(), _buffer.begin() + bytes_recvd);
                boost::asio::ip::udp::endpoint ep = _remote_endpoint;
                boost::asio::post(
                    _pool,
                    [this, self, _save_buffer = std::move(_save_buffer), ep]() mutable
                    {
                        this->process_packet(std::move(_save_buffer), ep);
                        return;
                    }
                );
            }
            this->Rx();
        }
    );
}

void ServerRoom::Tx()
{
    // Build and send GameStatePacket to all connected clients
    if (!_game) {
        std::cerr << "[SERVER_TX] WARNING: _game is nullptr, cannot send game state!" << std::endl;
        return;
    }

    GameStatePacket state;
    state.frame = _frame++;
    state.score = static_cast<int>(_game->getScore());
    state.gameOver = _game->isGameOver();

    auto &reg = _game->getRegistry();
    auto &positions = reg.get_components<PositionComponent>();
    auto &healths = reg.get_components<HealthComponent>();
    auto &controls = reg.get_components<Controllable>();
    auto &damages = reg.get_components<DamageComponent>();

    // Snapshot entities that have a Position
    for (std::size_t i = 0; i < positions.size(); ++i) {
        auto pos = positions.get_ptr(i);
        if (!pos)
            continue;

        EntitySnapshot snap;
        snap.entityId = static_cast<uint32_t>(i);
        snap.x = pos->x;
        snap.y = pos->y;
        snap.rotation = 0.0f;
        auto hp = healths.get_ptr(i);
        snap.health = hp ? hp->hp : 0;
        
        // Determine entity type:
        // 0 = Player (has Controllable)
        // 1 = Enemy (has health > 0 and no Controllable)
        // 2 = Projectile (has damage but no health component or health = 0)
        auto ctrl = controls.get_ptr(i);
        if (ctrl) {
            snap.type = 0;  // Player
            snap.playerId = ctrl->playerId;  // Send player ID for multiplayer rendering
        } else {
            auto dmg = damages.get_ptr(i);
            if (dmg && snap.health == 0) {
                snap.type = 2;  // Projectile (has damage and no HP)
            } else {
                snap.type = 1;  // Enemy
        }
        snap.playerId = 255;  // No player ID for non-player entities
        }
        
        // Log réduit: afficher seulement toutes les 60 frames (~1 seconde)
        // Pour éviter de spammer la console
        // std::cout << "[SERVER_TX] Entity " << i << " type=" << (int)snap.type 
        //           << " playerId=" << (int)snap.playerId
        //           << " pos=(" << snap.x << "," << snap.y << ") hp=" << snap.health << std::endl;
        
        state.entities.push_back(snap);
    }
    
    // Log périodique: afficher un résumé toutes les 60 frames (~1 seconde à 60Hz)
    static uint32_t logCounter = 0;
    if (++logCounter >= 60) {
        logCounter = 0;
        std::cout << "[SERVER] Broadcast frame " << _frame 
                  << " - " << state.entities.size() << " entities sent to " 
                  << std::count_if(_clients.begin(), _clients.end(), [](auto& c){ return c.has_value(); })
                  << " clients" << std::endl;
    }    // Serialize packet
    auto buffer = _manager.buildPacket(state);

    // Send to all known clients
    for (auto &opt_ep : _clients) {
        if (!opt_ep.has_value())
            continue;
        auto ep = opt_ep.value();
        auto buf_ptr = std::make_shared<std::vector<uint8_t>>(buffer);
        _socket.async_send_to(
            boost::asio::buffer(*buf_ptr), ep,
            [buf_ptr](const boost::system::error_code &err, std::size_t) {
                if (err) {
                    // Optional: log send error per-client
                }
            }
        );
    }
    return;
}

void ServerRoom::run()
{
    auto lastUpdate = std::chrono::steady_clock::now();
    auto lastTimeoutCheck = std::chrono::steady_clock::now();

    _running.store(true, std::memory_order_relaxed);
    while (_running.load(std::memory_order_relaxed)) {
        auto now = std::chrono::steady_clock::now();
        float dt = std::chrono::duration<float>(now - lastUpdate).count();
        lastUpdate = now;

        // UPDATE GAME LOGIC (60 FPS) only when enough players are present
        if (_game && _started) {
            _game->update(dt);
            
            // BROADCAST GAME STATE to all clients
            Tx();
            
            // CHECK GAME OVER - Si un joueur meurt, arrêter la partie et renvoyer au lobby
            if (_game->isGameOver()) {
                std::cout << "[SERVER_ROOM] ========================================" << std::endl;
                std::cout << "[SERVER_ROOM] GAME OVER DETECTED - Stopping game..." << std::endl;
                std::cout << "[SERVER_ROOM] Returning players to lobby..." << std::endl;
                std::cout << "[SERVER_ROOM] ========================================" << std::endl;
                
                // TODO: Envoyer un paquet GAME_OVER aux clients pour les renvoyer au lobby
                // Pour l'instant, on arrête juste le jeu
                _started = false;
                _game.reset();  // Détruit le serveur de jeu
                
                // Réinitialiser les flags "ready" des clients
                for (auto& [playerId, info] : _clientsInfo) {
                    info.readyToStart = false;
                }
                
                std::cout << "[SERVER_ROOM] Game stopped. Clients must reconnect to play again." << std::endl;
            }
        } else if (!_started && _game) {
            std::cout << "[SERVER_ROOM] WARNING: Game exists but not started (_started=false)" << std::endl;
        } else if (_started && !_game) {
            std::cout << "[SERVER_ROOM] WARNING: Game should be started but _game is nullptr!" << std::endl;
        }

        // Check for client timeouts every 5 seconds
        auto timeSinceTimeoutCheck = std::chrono::duration_cast<std::chrono::seconds>(now - lastTimeoutCheck).count();
        if (timeSinceTimeoutCheck >= 5) {
            lastTimeoutCheck = now;
            
            // Find timed-out clients (no heartbeat for 10 seconds)
            std::vector<uint8_t> timedOutClients;
            for (const auto& [playerId, info] : _clientsInfo) {
                auto timeSinceHeartbeat = std::chrono::duration_cast<std::chrono::seconds>(
                    now - info.lastHeartbeat).count();
                
                if (timeSinceHeartbeat > 10) {
                    timedOutClients.push_back(playerId);
                    std::cout << "[SERVER] Client timeout detected - player " 
                              << static_cast<int>(playerId) << " (no heartbeat for " 
                              << timeSinceHeartbeat << "s)" << std::endl;
                }
            }
            
            // Remove timed-out clients
            for (uint8_t playerId : timedOutClients) {
                _clientsInfo.erase(playerId);
                RemoveSpecificClient(static_cast<std::size_t>(playerId));
                std::cout << "[SERVER] Removed timed-out player " << static_cast<int>(playerId) << std::endl;
            }
        }

        // Avoid 100% CPU
        std::this_thread::sleep_for(std::chrono::milliseconds(10));
    }
}

void ServerRoom::startLoop()
{
    if (_running.load(std::memory_order_relaxed))
        return;
    _gameLoopThread = std::thread(&ServerRoom::run, this);
}

void ServerRoom::stopLoop()
{
    _running.store(false, std::memory_order_relaxed);
    if (_gameLoopThread.joinable())
        _gameLoopThread.join();
}

Spawn::Spawn() : _idx(0)
{
}

std::size_t Spawn::SpawnObject()
{
    if (!_free_idx.empty()) {
        std::size_t idx = _free_idx.back();
        _free_idx.pop_back();
        return idx;
    }
    return _idx++;
}
