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
    _strand(boost::asio::make_strand(io))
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

void ServerRoom::AddClient(boost::asio::ip::udp::endpoint ep_client)
{
    std::size_t idx = this->SpawnObject();
    if (_clients.size() > idx) {
        _clients[idx] = ep_client;
    } else {
        _clients.push_back(ep_client);
    }
    return;
}

void ServerRoom::RemoveSpecificClient(std::size_t idx)
{
    if (_clients.size() > idx) {
        this->_idx--;
        _clients[idx].reset();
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
    std::cout << "[SERVER ROOM]: Read Packet." << std::endl;

    auto packets = _manager.parsePacket(data);
    if (!packets) {
        std::cerr << "[SERVER ROOM]: Invalid or incomplete packet." << std::endl;
        return;
    }
    if (packets->getType() == PacketType::INPUT) {
        auto game_state = dynamic_cast<InputPacket *>(packets.get());
        if (game_state) {
            // Créer une copie du packet avant de libérer le unique_ptr
            auto game_state_copy = new InputPacket(*game_state);
            _instance_game->setData({game_state_copy});
        }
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
                std::cout << "[SERVER ROOM]["<< _idx << "]: Rx (" << errc.message() << ")." << std::endl;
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
    auto packets = _instance_game->getData();
    clientPackets client;
    client.endpoint = _remote_endpoint;
    for (auto &array_binary : packets)
        client.entitiesData.push_back(_manager.buildPacket(*array_binary));
    _client_packets.push_back(client);
    for (clientPackets &data : _client_packets) {
        for (auto entityData : data.entitiesData) {
            _socket.async_send_to(
                boost::asio::buffer(entityData),
                data.endpoint,
                boost::asio::bind_executor(
                    _strand,
                    [this](boost::system::error_code errc, std::size_t bytes_send) {
                        if (errc) {
                            std::cout << "[SERVER ROOM]["<< this->_idx << "]: Tx (" << errc.message() << ")." << std::endl;
                        }
                    }
                )
            );
        }
        data.entitiesData.clear();
    }
    return;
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
