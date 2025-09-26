/*
** EPITECH PROJECT, 2025
** G-CPP-500-COT-5-1-rtype-2 [WSL: Ubuntu]
** File description:
** receive_system
*/

#ifndef RECEIVE_SYSTEM_HPP_
#define RECEIVE_SYSTEM_HPP_
#include "../../Include/R-Type.hpp"

class UDPServer : public std::enable_shared_from_this<UDPServer> {
    public:
        UDPServer(boost::asio::io_context &io, short port, std::size_t worker_threads);
        ~UDPServer();
    private:
        boost::asio::io_context &_io;
        boost::asio::thread_pool _pool;
        boost::asio::ip::udp::socket _socket;
        boost::asio::ip::udp::endpoint _remote_endpoint;
        boost::asio::strand<boost::asio::io_context::execution_context> _strand;
};


#endif /* !RECEIVE_SYSTEM_HPP_ */
