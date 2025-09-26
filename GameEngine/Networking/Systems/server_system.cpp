/*
** EPITECH PROJECT, 2025
** G-CPP-500-COT-5-1-rtype-2 [WSL: Ubuntu]
** File description:
** server_system
*/

#include "server_system.hpp"

UDPServer::UDPServer(boost::asio::io_context &io, short port, std::size_t worker_threads) :
    _io(io), _pool(worker_threads),
    _socket(io, boost::asio::ip::udp::endpoint(boost::asio::ip::udp::v4(), port)),
    _strand(boost::asio::make_strand(io))
{
    return;
}

UDPServer::~UDPServer()
{
    _pool.join();
}

namespace systems {
    void server_system(registry &r)
    {
        boost::asio::io_context io;
        UDPServer s(io, 3000, 4);
        return;
    }
}

// extern "C" void register_system(registry &r)
// {
//     r.add_system(systems::server_system);
//     return;
// }

int main()
{
    boost::asio::io_context io;
    UDPServer s(io, 3000, 4);
    return 0;
}
