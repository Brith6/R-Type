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
#include "../../RType-Game/Packets/InstanceGame.hpp"
#include "../../RType-Game/Packets/IPacket.hpp"
#include "../../RType-Game/Packets/GameStatePacket.hpp"
#include "../../RType-Game/Packets/InputPacket.hpp"
#include "../../RType-Game/Packets/RTypeGame.hpp"
#include "../PacketsManager.hpp"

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
        graphics::IGraphicsBackend* _backend;
        std::unique_ptr<InstanceGame> _instance_game;
        PacketsManager _manager;
};

#endif /* !CLIENTROOM_HPP_ */
