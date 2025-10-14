/*
** EPITECH PROJECT, 2025
** Networking [WSL: Ubuntu]
** File description:
** ClientRoom
*/

#include "ClientRoom.hpp"

ClientRoom::ClientRoom(boost::asio::io_context &io_context, const std::string &host, short port) :
    _socket(io_context, boost::asio::ip::udp::endpoint(boost::asio::ip::udp::v4(), 0)),
    _server_endpoint(boost::asio::ip::address::from_string(host), port)
{
    _instance_game = std::make_unique<RTypeGame>(_backend);
    _instance_game->start();
    this->Tx();
    return;
}

ClientRoom::~ClientRoom()
{
}

void ClientRoom::Rx()
{
    std::cout << "[CLIENT ROOM]: Rx" << std::endl;
    _socket.async_receive_from(
        boost::asio::buffer(_recv_buffer), _server_endpoint,
        [this](std::error_code ec, std::size_t bytes_recvd) {
            if (!ec && bytes_recvd > 0) {
                auto packets = _manager.parsePacket(_recv_buffer);
                if (!packets) {
                    std::cout << "[CLIENT ROOM]: Invalid or incomplete packet." << std::endl;
                    return;
                }
                if (packets->getType() == PacketType::GAME_STATE) {
                    auto game_state = dynamic_cast<GameStatePacket *>(packets.get());
                    _instance_game->setData({game_state});
                }
                this->Tx();
            }
        });
}

void ClientRoom::Tx()
{
    auto packets = _instance_game->getData();

    for (auto &p : packets) {
        auto input = dynamic_cast<InputPacket *>(p);
        if (input) {
            auto data = _manager.buildPacket(*p);
            _socket.async_send_to(
                boost::asio::buffer(data), _server_endpoint,
                [this](std::error_code ec, std::size_t) {
                    if (!ec) {
                        this->Rx();
                    }
                });
        }
    }
}
