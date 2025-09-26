/*
** EPITECH PROJECT, 2025
** G-CPP-500-COT-5-1-rtype-2 [WSL: Ubuntu]
** File description:
** send_system
*/

#ifndef SEND_SYSTEM_HPP_
#define SEND_SYSTEM_HPP_
#include "../../Registry/Registry.hpp"

class UDPClient {
    public:
        UDPClient(boost::asio::io_context &io, const std::string &host, short port);
        ~UDPClient();
        void TX();
        void RX();
    private:
        boost::asio::io_context &_io;
        boost::asio::ip::udp::socket _socket;
        boost::asio::ip::udp::endpoint _server_hub_endpoint;
        boost::asio::ip::udp::endpoint _server_game_endpoint;
        short _server_hub_port;
        short _server_game_port;
};

#endif /* !SEND_SYSTEM_HPP_ */
