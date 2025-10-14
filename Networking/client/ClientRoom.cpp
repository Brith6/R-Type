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
    
    this->Tx();
    return;
}

ClientRoom::~ClientRoom()
{
}

void ClientRoom::Rx()
{
    _socket.async_receive_from(
        boost::asio::buffer(_recv_buffer), _server_endpoint,
        [this](std::error_code ec, std::size_t bytes_recvd) {
            if (!ec && bytes_recvd > 0) {
                std::cout << "Réponse: " << std::string(_recv_buffer.begin(), _recv_buffer.begin() + bytes_recvd) << std::endl;
                this->Tx();
            }
        });
}

void ClientRoom::Tx()
{
    _message = "Send message";
    _socket.async_send_to(
        boost::asio::buffer(_message), _server_endpoint,
        [this](std::error_code ec, std::size_t) {
            if (!ec) {
                this->Rx();
            }
        });
}
