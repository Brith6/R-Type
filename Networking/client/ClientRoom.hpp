/*
** EPITECH PROJECT, 2025
** Networking [WSL: Ubuntu]
** File description:
** ClientRoom
*/

#ifndef CLIENTROOM_HPP_
#define CLIENTROOM_HPP_
#include <boost/asio.hpp>
#include <boost/thread/thread_pool.hpp>
#include <boost/lockfree/queue.hpp>
#include <iostream>

class ClientRoom {
    public:
        ClientRoom(boost::asio::io_context& io_context, const std::string& host, short port);
        ~ClientRoom();
        void Rx();
        void Tx();
    private:
        boost::asio::ip::udp::socket _socket;
        boost::asio::ip::udp::endpoint _server_endpoint;
        std::string _message;
        std::vector<uint8_t> _recv_buffer{std::vector<uint8_t>(1024)};
};

#endif /* !CLIENTROOM_HPP_ */
