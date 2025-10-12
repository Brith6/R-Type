/*
** EPITECH PROJECT, 2025
** Rebirth [WSL: Ubuntu]
** File description:
** server
*/

#include <iostream>
#include "ServerHub.hpp"

ServerHub::ServerHub(boost::asio::io_context &io, short port) :
    _io(io),
    _acceptor(io, boost::asio::ip::tcp::endpoint(boost::asio::ip::tcp::v4(), port))
{
}

ServerHub::~ServerHub()
{
}

void ServerHub::start()
{
}

void ServerHub::stop()
{
}

void ServerHub::run()
{
}

void ServerHub::startAccept()
{
}

void ServerHub::handleAccept(std::shared_ptr<boost::asio::ip::tcp::socket> socket)
{
}

void ServerHub::handleWrite(std::shared_ptr<boost::asio::ip::tcp::socket> socket, std::vector<u_int8_t> buffer, std::size_t bytes_transferred)
{
}

void ServerHub::Rx()
{
}

void ServerHub::Tx()
{
}
