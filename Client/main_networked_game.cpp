/*
** EPITECH PROJECT, 2025
** R-Type Networked Game Client
** File description:
** Client graphique qui se connecte à une room UDP pour jouer en réseau
*/

#include <iostream>
#include <boost/asio.hpp>
#include <thread>
#include "../Networking/client/ClientRoom.hpp"

void print_usage(const char* program_name) {
    std::cout << "Usage: " << program_name << " <server_ip> <server_port>" << std::endl;
    std::cout << "Example: " << program_name << " 127.0.0.1 4242" << std::endl;
}

int main(int argc, char** argv) {
    if (argc != 3) {
        print_usage(argv[0]);
        return 1;
    }

    std::string server_ip = argv[1];
    int server_port = std::atoi(argv[2]);

    if (server_port <= 0 || server_port > 65535) {
        std::cerr << "Error: Invalid port number" << std::endl;
        return 1;
    }

    try {
        std::cout << "=== R-Type Networked Game Client ===" << std::endl;
        std::cout << "Connecting to " << server_ip << ":" << server_port << std::endl;

        boost::asio::io_context io_context;
        auto guard = boost::asio::make_work_guard(io_context);

        // Créer le client room qui gère la connexion UDP
        ClientRoom client_room(io_context, server_ip, server_port);

        // Thread pour le réseau
        std::thread net_thread([&io_context]() {
            io_context.run();
        });

        // Boucle de jeu principale (bloquante)
        client_room.run();

        std::cout << "\n=== Game Ended ===" << std::endl;

        // Cleanup
        guard.reset();
        io_context.stop();
        if (net_thread.joinable()) {
            net_thread.join();
        }

    } catch (const std::exception& e) {
        std::cerr << "ERROR: " << e.what() << std::endl;
        return 1;
    }

    return 0;
}
