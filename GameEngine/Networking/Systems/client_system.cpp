/*
** EPITECH PROJECT, 2025
** G-CPP-500-COT-5-1-rtype-2 [WSL: Ubuntu]
** File description:
** client_system
*/

#include "client_system.hpp"

UDPClient::UDPClient(boost::asio::io_context &io, const std::string &host, short port) :
    _io(io),
    _socket(io, boost::asio::ip::udp::endpoint(boost::asio::ip::udp::v4(), 0)),
    _server_hub_endpoint(boost::asio::ip::address::from_string(host), port)
{
    _server_hub_port = port;
    _server_game_port = 0;
    return;
}

UDPClient::~UDPClient()
{
    return;
}

void UDPClient::TX()
{
}

void UDPClient::RX()
{
}

namespace systems {
    void client_system(registry &r)
    {
        static boost::asio::io_context io;
        static UDPClient c(io, "127.0.0.1", 3000);
        return;
    }
}

// extern "C" void register_system(registry &r)
// {
//     r.add_system(systems::client_system);
//     return;
// }

int main()
{
    boost::asio::io_context io;
    UDPClient c(io, "127.0.0.1", 3000);
    return 0;
}
