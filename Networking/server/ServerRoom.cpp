/*
** EPITECH PROJECT, 2025
** Rebirth [WSL: Ubuntu]
** File description:
** ServerRoom
*/

#include "ServerRoom.hpp"

ServerRoom::ServerRoom(std::size_t idx, boost::asio::io_context &io, short port, std::size_t worker_threads) :
    Spawn(),
    _io(io),
    _pool(worker_threads),
    _socket(io, boost::asio::ip::udp::endpoint(boost::asio::ip::udp::v4(), port)),
    _strand(boost::asio::make_strand(io)),
    _next_player_id(1),
    _frame_count(0)
{
    _idx = idx;
    boost::asio::ip::udp::endpoint local_endpoint = _socket.local_endpoint();
    std::cout << " -> [SERVER ROOM]["<< _idx << "]: Creation (port = " << local_endpoint.port() << ")." << std::endl;
    _port = local_endpoint.port();
    _buffer.resize(65536); // Allocate 64KB buffer for UDP packets
    _instance_game = std::make_unique<RTypeGame>(_backend);
    _instance_game->start();
    return;
}

ServerRoom::~ServerRoom()
{
    std::cout << " -> [SERVER ROOM]["<< _idx << "]: Destruction." << std::endl;
    return;
}

// Ces méthodes sont dépréciées - utiliser addClient/removeClient à la place
void ServerRoom::AddClient(boost::asio::ip::udp::endpoint ep_client)
{
    // Utiliser addClient() plutôt que cette méthode
    addClient(ep_client);
}

void ServerRoom::RemoveSpecificClient(std::size_t idx)
{
    // Utiliser removeClient(playerId) plutôt que cette méthode
    if (idx <= UINT8_MAX) {
        removeClient(static_cast<uint8_t>(idx));
    }
}

void ServerRoom::RemoveAllClient()
{
    std::lock_guard<std::mutex> lock(_clients_mutex);
    _clients.clear();
}

unsigned short ServerRoom::getPort() const
{
    return _port;
}

void ServerRoom::process_packet(std::vector<u_int8_t> data, boost::asio::ip::udp::endpoint client_ep)
{
    auto packets = _manager.parsePacket(data);
    if (!packets) {
        std::cerr << "[SERVER ROOM]: Invalid or incomplete packet." << std::endl;
        return;
    }
    
    // Traiter les PING immédiatement
    if (packets->getType() == PacketType::PING) {
        auto ping = dynamic_cast<PingPacket*>(packets.get());
        
        if (ping) {
            // Créer PONG immédiatement
            auto pong = std::make_shared<PongPacket>();
            pong->pingId = ping->pingId;
            pong->clientTimestamp = ping->timestamp;
            pong->serverTimestamp = std::chrono::duration_cast<std::chrono::microseconds>(
                std::chrono::steady_clock::now().time_since_epoch()
            ).count();
            
            std::vector<uint8_t> pong_data = _manager.buildPacket(*pong);
            _socket.async_send_to(
                boost::asio::buffer(pong_data),
                client_ep,
                boost::asio::bind_executor(
                    _strand,
                    [this, client_ep](boost::system::error_code errc, std::size_t bytes_send) {
                        if (errc) {
                            std::cout << "[SERVER ROOM] PONG send error to " << client_ep 
                                      << " (" << errc.message() << ")" << std::endl;
                        } else {
                            std::cout << "[SERVER] Sent PONG to " << client_ep << std::endl;
                        }
                    }
                )
            );
            
            return;  // Don't process further
        }
    }
    
    // Vérifier si c'est un nouveau client
    uint8_t playerId = 0;
    {
        std::lock_guard<std::mutex> lock(_clients_mutex);
        
        // Chercher le client par son endpoint
        auto it = std::find_if(_clients.begin(), _clients.end(),
            [&client_ep](const std::pair<uint8_t, ClientInfo>& p) {
                return p.second.endpoint.address() == client_ep.address() &&
                       p.second.endpoint.port() == client_ep.port();
            }
        );
        
        if (it != _clients.end()) {
            playerId = it->first;
            updateClientActivity(playerId);
        } else {
            // Nouveau client - l'ajouter
            playerId = addClient(client_ep);
            std::cout << "[SERVER] NEW CLIENT ADDED with playerId " << (int)playerId << std::endl;
        }
    }
    
    if (packets->getType() == PacketType::INPUT) {
        auto inputPkt = dynamic_cast<InputPacket *>(packets.get());
        if (inputPkt) {
            // VALIDATION DES SEQUENCES
            uint32_t seq = inputPkt->sequence;
            
            if (_last_sequence.find(playerId) != _last_sequence.end()) {
                uint32_t expected = _last_sequence[playerId] + 1;
                
                if (seq < expected) {
                    std::cout << "[SERVER] WARNING: Old packet received (seq=" 
                              << seq << ", expected=" << expected << ")" << std::endl;
                    return;  // Ignore les paquets anciens
                }
                
                if (seq > expected) {
                    std::cout << "[SERVER] WARNING: Packet loss detected! "
                              << "Missing " << (seq - expected) << " packets "
                              << "(player " << (int)playerId << ")" << std::endl;
                }
            }
            
            _last_sequence[playerId] = seq;  // Update last seen sequence
            
            // Créer une copie du packet avant de libérer le unique_ptr
            auto game_state_copy = new InputPacket(*inputPkt);
            _instance_game->setData({game_state_copy});
        }
    }
}

void ServerRoom::Rx()
{
    auto self = shared_from_this();
    auto recv_endpoint = std::make_shared<boost::asio::ip::udp::endpoint>();

    _socket.async_receive_from(
        boost::asio::buffer(_buffer),
        *recv_endpoint,
        [this, self, recv_endpoint](boost::system::error_code errc, std::size_t bytes_recvd) {
            if (errc) {
                std::cout << "[SERVER ROOM]["<< _idx << "]: Rx (" << errc.message() << ")." << std::endl;
            } else {
                _save_buffer = std::vector<uint8_t>(_buffer.begin(), _buffer.begin() + bytes_recvd);
                boost::asio::ip::udp::endpoint ep = *recv_endpoint;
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
    auto packets = _instance_game->getData();
    
    {
        std::lock_guard<std::mutex> lock(_clients_mutex);
        
        if (_frame_count % 60 == 0) {  // Log every 60 frames (~1 sec)
            std::cout << "[SERVER TX] Clients connected: " << _clients.size() 
                      << ", packets to send: " << packets.size() << std::endl;
        }
        
        // Envoyer à tous les clients connectés
        for (auto& [playerId, clientInfo] : _clients) {
            for (auto& array_binary : packets) {
                std::vector<uint8_t> entityData = _manager.buildPacket(*array_binary);
                
                _socket.async_send_to(
                    boost::asio::buffer(entityData),
                    clientInfo.endpoint,
                    boost::asio::bind_executor(
                        _strand,
                        [this, playerId](boost::system::error_code errc, std::size_t bytes_send) {
                            if (errc) {
                                std::cout << "[SERVER ROOM]["<< this->_idx << "]: Tx error to player " 
                                          << (int)playerId << " (" << errc.message() << ")." << std::endl;
                            }
                        }
                    )
                );
            }
        }
    }
    
    _frame_count++;
}

uint8_t ServerRoom::addClient(const boost::asio::ip::udp::endpoint& endpoint) {
    std::lock_guard<std::mutex> lock(_clients_mutex);
    
    uint8_t playerId = _next_player_id++;
    _clients.emplace(playerId, ClientInfo(endpoint, playerId));
    
    std::cout << "[SERVER ROOM] Client connected: " << endpoint.address().to_string()
              << ":" << endpoint.port() << " assigned player ID " << (int)playerId << std::endl;
    
    return playerId;
}

void ServerRoom::removeClient(uint8_t playerId) {
    std::lock_guard<std::mutex> lock(_clients_mutex);
    
    auto it = _clients.find(playerId);
    if (it != _clients.end()) {
        std::cout << "[SERVER ROOM] Client " << (int)playerId << " disconnected" << std::endl;
        _clients.erase(it);
    }
}

void ServerRoom::updateClientActivity(uint8_t playerId) {
    std::lock_guard<std::mutex> lock(_clients_mutex);
    
    auto it = _clients.find(playerId);
    if (it != _clients.end()) {
        it->second.lastActivity = std::chrono::steady_clock::now();
    }
}

void ServerRoom::cleanupInactiveClients() {
    std::lock_guard<std::mutex> lock(_clients_mutex);
    auto now = std::chrono::steady_clock::now();
    
    auto it = _clients.begin();
    while (it != _clients.end()) {
        auto elapsed = std::chrono::duration_cast<std::chrono::seconds>(
            now - it->second.lastActivity
        ).count();
        
        if (elapsed > 10) {  // 10 secondes de timeout
            std::cout << "[SERVER ROOM] Client " << (int)it->first 
                      << " timed out (inactive for " << elapsed << "s)" << std::endl;
            it = _clients.erase(it);
        } else {
            ++it;
        }
    }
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
