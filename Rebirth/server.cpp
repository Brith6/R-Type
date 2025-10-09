/*
** EPITECH PROJECT, 2025
** Rebirth [WSL: Ubuntu]
** File description:
** server
*/

#include <iostream>
#include "server.hpp"

TCPServerHub::TCPServerHub(boost::asio::io_context &io, short port) : _io(io)
{
    _port = port;

}

int main(int ac, char **av)
{
    return 0;
}
