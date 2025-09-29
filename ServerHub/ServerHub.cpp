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
    _buffer = std::vector<u_int8_t>(1500);
    _systems[communication::typePacket::authentification] =
    [this](TCPServerHub &instance, std::shared_ptr<boost::asio::ip::tcp::socket> &socket)
    {
        std::vector<u_int8_t> response;
        boost::asio::async_write(
            *socket,
            boost::asio::buffer(response),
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
        return;
    };
    _systems[communication::typePacket::loginGame] =
    [this](TCPServerHub &instance, std::shared_ptr<boost::asio::ip::tcp::socket> &socket)
    {
        std::vector<u_int8_t> response;
        boost::asio::async_write(
            *socket,
            boost::asio::buffer(response),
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
        return;
    };
    _systems[communication::typePacket::loginServerHub] =
    [this](TCPServerHub &instance, std::shared_ptr<boost::asio::ip::tcp::socket> &socket)
    {
        std::vector<u_int8_t> response;
        boost::asio::async_write(
            *socket,
            boost::asio::buffer(response),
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
        return;
    };
    _systems[communication::typePacket::logoutGame] =
    [this](TCPServerHub &instance, std::shared_ptr<boost::asio::ip::tcp::socket> &socket)
    {
        std::vector<u_int8_t> response;
        boost::asio::async_write(
            *socket,
            boost::asio::buffer(response),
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
        return;
    };
    _systems[communication::typePacket::logoutServerHub] =
    [this](TCPServerHub &instance, std::shared_ptr<boost::asio::ip::tcp::socket> &socket)
    {
        std::vector<u_int8_t> response;
        boost::asio::async_write(
            *socket,
            boost::asio::buffer(response),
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
        return;
    };
    _systems[communication::typePacket::syncServerGame] =
    [this](TCPServerHub &instance, std::shared_ptr<boost::asio::ip::tcp::socket> &socket)
    {
        std::vector<u_int8_t> response;
        boost::asio::async_write(
            *socket,
            boost::asio::buffer(response),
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
        return;
    };
    _systems[communication::typePacket::tokens] =
    [this](TCPServerHub &instance, std::shared_ptr<boost::asio::ip::tcp::socket> &socket)
    {
        std::vector<u_int8_t> response;
        boost::asio::async_write(
            *socket,
            boost::asio::buffer(response),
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
        return;
    };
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

    socket->async_read_some(
        boost::asio::buffer(_buffer),
        [this, socket, _buffer = std::move(_buffer)](const boost::system::error_code &errc, std::size_t bytes_transferred)
        {
            if (!errc) {
                this->handleWrite(socket, _buffer, bytes_transferred);
            } else if (errc == boost::asio::error::eof) {
                std::cerr << "[SERVER]: Client disconnected." << std::endl;
            } else {
                std::cerr << "[SERVER]: Error: " << errc.message() << std::endl;
            }
        }
    );
    return;
}

void TCPServerHub::handleWrite(std::shared_ptr<boost::asio::ip::tcp::socket> socket, std::vector<u_int8_t> buffer, std::size_t bytes_transferred)
{
    auto response = std::vector<u_int8_t>(std::move(buffer));

    response = xor_crypt(response);
    response = decompress_lz4(response);

    communication::FPacket FPacket;
    std::memcpy(&FPacket, &response, sizeof(response));
    _systems[FPacket.type](*this, socket);
}

void TCPServerHub::handleAuthentification(TCPServerHub &instance, std::shared_ptr<boost::asio::ip::tcp::socket> &socket, std::vector<u_int8_t> &buffer)
{
}
