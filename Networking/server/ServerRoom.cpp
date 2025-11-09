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
            PongPacket pong;
            pong.pingId = pingPkt->pingId;
            pong.clientTimestamp = pingPkt->timestamp;
            pong.serverTimestamp = std::chrono::duration_cast<std::chrono::microseconds>(
                std::chrono::steady_clock::now().time_since_epoch()).count();

            auto buf = _manager.buildPacket(pong);
            auto buf_ptr = std::make_shared<std::vector<uint8_t>>(std::move(buf));
            std::cout << "[SERVER ROOM] Sending PONG to " << client_ep << " (size=" << buf_ptr->size() << ")" << std::endl;
            _socket.async_send_to(
                boost::asio::buffer(*buf_ptr), client_ep,
                [buf_ptr, client_ep](const boost::system::error_code &err, std::size_t bytes_sent) {
                    if (err) {
                        std::cerr << "[SERVER ROOM] Failed to send PONG to " << client_ep << " : " << err.message() << std::endl;
                    } else {
                        std::cout << "[SERVER ROOM] PONG sent to " << client_ep << " (" << bytes_sent << " bytes)" << std::endl;
                    }
                }
            );
        } catch (...) {
            // don't let diagnostics crash the server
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
    if (!_game)
        return;

    GameStatePacket state;
    state.frame = _frame++;
    state.score = static_cast<int>(_game->getScore());
    state.gameOver = _game->isGameOver();

    auto &reg = _game->getRegistry();
    auto &positions = reg.get_components<Position>();
    auto &healths = reg.get_components<Health>();
    auto &controls = reg.get_components<Controllable>();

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
        snap.health = hp ? hp->current : 0;
        // Simple typing: player if has Controllable, otherwise enemy/other
        snap.type = controls.get_ptr(i) ? 0 : 1;
        state.entities.push_back(snap);
    }

    // Serialize packet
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
