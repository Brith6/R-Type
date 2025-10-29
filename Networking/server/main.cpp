/*
** EPITECH PROJECT, 2025
** Rebirth [WSL: Ubuntu]
** File description:
** main
*/

#include "RoomManager.hpp"
#include "ServerHub.hpp"

int main(int ac, char **av)
{
    boost::asio::io_context io;
    ServerHub s(io, 0);
    
    // Obtenir le port réel assigné au serveur HUB
    std::cout << " ----> [SERVER HUB PORT]: Use this command to connect:" << std::endl;
    std::cout << " ----> ./r-type_client 127.0.0.1 <PORT_FROM_ABOVE>" << std::endl;
    
    std::thread io_thread(
        [&io]()
        {
            std::cout << " ----> [SRVER HUB]: Server in progress." << std::endl;
            io.run();
            std::cout << " ----> [SRVER HUB]: io_context stopped." << std::endl;
            return;
        }
    );
    s.start();
    while (!lp) {
        usleep(100000);
    }
    io.stop();
    if (io_thread.joinable())
        io_thread.join();
    return 0;
}
