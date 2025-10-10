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
    boost::asio::ip::udp::endpoint local_endpoint = _socket.local_endpoint();
    std::cout << " -> [SERVER ROOM]["<< _idx << "]: Creation (port = " << local_endpoint.port() << ")." << std::endl;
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

void ServerRoom::Rx()
{
    return;
}

void ServerRoom::Tx()
{
    //je dois maintenant preparer les packets qui seront serialiser et envoyer.
    for (clientPackets &data : _client_packets) {
        for (auto entityData : data.entitiesData) {
            entityData = compress_lz4(entityData);
            entityData = xor_crypt(entityData);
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
