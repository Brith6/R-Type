/*
** EPITECH PROJECT, 2025
** G-CPP-500-COT-5-1-rtype-2 [WSL: Ubuntu]
** File description:
** server_system
*/

#include "server_system.hpp"

UDPServer::UDPServer(registry &r, boost::asio::io_context &io, short port, std::size_t worker_threads, std::size_t clients = 1) :
    _r(r),
    _io(io), _pool(worker_threads),
    _socket(io, boost::asio::ip::udp::endpoint(boost::asio::ip::udp::v4(), port)),
    _strand(boost::asio::make_strand(io))
{
    _clients = clients;
    _isRunning = false;
    return;
}

UDPServer::~UDPServer()
{
    _pool.join();
}

void UDPServer::getClient(boost::asio::ip::udp::endpoint client_ep)
{
    if (_list_client.size() == _clients)
        return;
    _list_client.push_back(client_ep);
    if (_list_client.size() == _clients)
        _isRunning = true;
    return;
}

bool UDPServer::gameIsRunning()
{
    return _isRunning;
}

void process_packet(std::vector<u_int8_t> data, boost::asio::ip::udp::endpoint client_ep)
{
    std::vector<u_int8_t> load(data.begin(), data.end());
    load = xor_crypt(load);
    load = decompress_lz4(load);
    //gestion de la structure qui va me gerer les information sur le joueurs.
    //me servir de l'endpoint pour me reperer entre les differents joueurs.
    return;
}

void UDPServer::TX()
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
                            std::cout << "[SERVER]: Error." << std::endl;
                        }
                    }
                )
            );
        }
        data.entitiesData.clear();
    }
}

void UDPServer::RX()
{
    auto self = shared_from_this();

    _socket.async_receive_from(
        boost::asio::buffer(_buffer),
        _remote_endpoint,
        [this, self](boost::system::error_code errc, std::size_t bytes_recvd) {
            if (errc) {
                std::cout << "[SERVER]: Error." << std::endl;
            } else {
                _save_buffer = std::vector<u_int8_t>(_buffer.begin(), _buffer.begin() + bytes_recvd);
                boost::asio::ip::udp::endpoint ep = _remote_endpoint;
                boost::asio::post(_pool,
                    [this, self, _save_buffer = std::move(_save_buffer), ep]() mutable
                    {
                        process_packet(std::move(_save_buffer), ep);
                    }
                );
            }
            this->RX();
        }
    );
}

namespace systems {
    void server_system(registry &r)
    {
        static boost::asio::io_context io;
        auto server = std::make_shared<UDPServer>(r, io, 0, 4, 5);
        if (server->gameIsRunning()) {
            server->RX();
            server->TX();
        }
        return;
    }
}

extern "C" void register_system(registry &r)
{
    r.add_system(systems::server_system);
    return;
}
