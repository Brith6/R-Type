/*
** EPITECH PROJECT, 2025
** G-CPP-500-COT-5-1-rtype-2 [WSL: Ubuntu]
** File description:
** server_system
*/

#include "server_system.hpp"

UDPServerGame::UDPServerGame(registry &r, boost::asio::io_context &io, short port, std::size_t worker_threads, std::size_t clients = 1) :
    _r(r),
    _io(io), _pool(worker_threads),
    _socket(io, boost::asio::ip::udp::endpoint(boost::asio::ip::udp::v4(), port)),
    _strand(boost::asio::make_strand(io))
{
    _clients = clients;
    _isRunning = false;
    _buffer.resize(1500); // 1500 bytes ~ taille max d’un paquet UDP standard
    return;
}

UDPServerGame::~UDPServerGame()
{
    _pool.join();
}

void UDPServerGame::setClient(boost::asio::ip::udp::endpoint client_ep)
{
    if (_list_client.size() == _clients)
        return;
    auto it = std::find(_list_client.begin(), _list_client.end(), client_ep);
    if (it != _list_client.end()) {
        _list_client.push_back(client_ep);
        if (_list_client.size() == _clients)
            _isRunning = true;
    }
    return;
}

bool UDPServerGame::gameIsRunning()
{
    return _isRunning;
}

void process_packet(std::vector<u_int8_t> data, boost::asio::ip::udp::endpoint client_ep, registry &r)
{
    std::vector<u_int8_t> load(data.begin(), data.end());
    load = xor_crypt(load);
    load = decompress_lz4(load);
    //gestion de la structure qui va me gerer les information sur le joueurs.
    //me servir de l'endpoint pour me reperer entre les differents joueurs.
    // std::unordered_map<boost::asio::ip::udp::endpoint, > players;
    return;
}

void UDPServerGame::TX()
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

void UDPServerGame::RX()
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
                boost::asio::post(
                    _pool,
                    [this, self, _save_buffer = std::move(_save_buffer), ep]() mutable
                    {
                        process_packet(std::move(_save_buffer), ep, this->_r);
                        return;
                    }
                );
            }
            this->RX();
        }
    );
}

void start_tx_loop(std::shared_ptr<UDPServerGame> server, boost::asio::io_context &io)
{
    auto timer = std::make_shared<boost::asio::steady_timer>(io, std::chrono::milliseconds(16));

    timer->async_wait(
        [server, &io, timer](const boost::system::error_code &errc)
        {
            if (errc) {
                std::cout << "[SERVER]: Error: " << errc.message() << std::endl;
                return;
            }
            server->TX();
            timer->expires_after(std::chrono::microseconds(16));
            start_tx_loop(server, io);
        }
    );
    return;
}

namespace systems {
    void server_system(registry &r)
    {
        boost::asio::io_context io;
        auto server = std::make_shared<UDPServerGame>(r, io, 0, 4, 5);
        //je vais stocker les endpoints des clients comme des entitees.
        //les parcourrir pour renplir setclient
        // server->setClient(/*endpoint*/);
        std::thread io_thread(
            [&io]()
            {
                io.run();
                return;
            }
        );
        io_thread.detach();
        server->RX();
        if (server->gameIsRunning()) {
            start_tx_loop(server, io);
        }
        return;
    }
}

extern "C" void register_system(registry &r)
{
    r.add_system(systems::server_system);
    return;
}
