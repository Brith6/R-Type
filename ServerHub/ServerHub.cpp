/*
** EPITECH PROJECT, 2025
** G-CPP-500-COT-5-1-rtype-2 [WSL: Ubuntu]
** File description:
** TCPServerHub
*/

#include "ServerHub.hpp"

TCPServerHub::TCPServerHub(boost::asio::io_context &io, short port) :
    _io(io),
    _acceptor(io, boost::asio::ip::tcp::endpoint(boost::asio::ip::tcp::v4(), port))
{
    this->startAccept();
}

TCPServerHub::~TCPServerHub()
{
}

void TCPServerHub::start()
{
}

void TCPServerHub::run()
{
}

void TCPServerHub::stop()
{
}

void TCPServerHub::startAccept()
{
    auto socket = std::make_shared<boost::asio::ip::tcp::socket>(_io);
    _acceptor.async_accept(
        *socket,
        [this, socket](const boost::system::error_code &errc)
        {
            if (!errc) {
                this->handleAccept(socket);
            } else {
                std::cerr << "[SERVER]: Error: " << errc.message() << std::endl;
            }
            startAccept();
        }
    );
    return;
}

void TCPServerHub::handleAccept(std::shared_ptr<boost::asio::ip::tcp::socket> socket)
{
    std::cout << "New connection accepted." << std::endl;

    auto buffer = std::make_shared<std::vector<u_int8_t>>(1500);
    socket->async_read_some(
        boost::asio::buffer(*buffer),
        [this, socket, buffer](const boost::system::error_code &errc, std::size_t bytes_transferred)
        {
            if (!errc) {
                //code d'ecriture.
                this->handleWrite(socket, buffer, bytes_transferred);
            } else if (errc == boost::asio::error::eof) {
                std::cerr << "[SERVER]: Client disconnected." << std::endl;
            } else {
                std::cerr << "[SERVER]: Error: " << errc.message() << std::endl;
            }
        }
    );
    return;
}

void TCPServerHub::handleWrite(std::shared_ptr<boost::asio::ip::tcp::socket> socket, std::shared_ptr<std::vector<u_int8_t>> buffer, std::size_t bytes_transferred)
{
    auto response = std::make_shared<std::vector<u_int8_t>>(std::move(buffer));

    boost::asio::async_write(
        *socket,
        boost::asio::buffer(*response),
        [this, socket, response](const boost::system::error_code &errc, std::size_t bytes_transferred)
        {
            if (!errc) {
                this->handleAccept(socket);
            } else {
                std::cerr << "[SERVER]: Error: " << errc.message() << std::endl;
            }
            return;
        }
    );
}
