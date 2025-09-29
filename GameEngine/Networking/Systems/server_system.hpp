/*
** EPITECH PROJECT, 2025
** G-CPP-500-COT-5-1-rtype-2 [WSL: Ubuntu]
** File description:
** receive_system
*/

#ifndef RECEIVE_SYSTEM_HPP_
#define RECEIVE_SYSTEM_HPP_
#include "../../../Include/R-Type.hpp"
#include "../../Registry/Registry.hpp"

class UDPServerGame : public std::enable_shared_from_this<UDPServerGame> {
    public:
        UDPServerGame(registry &r, boost::asio::io_context &io, short port, std::size_t worker_threads, std::size_t client);
        ~UDPServerGame();
        void setClient(boost::asio::ip::udp::endpoint client_ep);
        bool gameIsRunning();
        void TX();
        void RX();
    private:
        boost::asio::io_context &_io;
        boost::asio::thread_pool _pool;
        boost::asio::ip::udp::socket _socket;
        boost::asio::ip::udp::endpoint _remote_endpoint;
        boost::asio::strand<boost::asio::io_context::executor_type> _strand;
        std::vector<u_int8_t> _buffer;
        std::vector<u_int8_t> _save_buffer;
        struct clientPackets {
            boost::asio::ip::udp::endpoint endpoint;
            std::vector<std::vector<u_int8_t>> entitiesData;
        };
        std::vector<clientPackets> _client_packets;
        std::vector<boost::asio::ip::udp::endpoint> _list_client;
        registry &_r;
        bool _isRunning;
        std::size_t _clients;
};


#endif /* !RECEIVE_SYSTEM_HPP_ */
