/*
** EPITECH PROJECT, 2025
** G-CPP-500-COT-5-1-rtype-2 [WSL: Ubuntu]
** File description:
** main
*/

#include "ServerHub.hpp"

int main(int ac, char **av)
{
    boost::asio::io_context io;
    TCPServerHub server(io, 3000);
    io.run();
    return 0;
}