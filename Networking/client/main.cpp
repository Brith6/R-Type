/*
** EPITECH PROJECT, 2025
** Networking [WSL: Ubuntu]
** File description:
** ClientRoom
*/

#include <iostream>
#include <boost/asio.hpp>
#include <boost/bind/bind.hpp>
#include <thread>
#include <mutex>
#include "../PacketsFactory.hpp"
#include "../LoginPackets.hpp"
#include "../RoomPackets.hpp"
#include "../PacketsManager.hpp"
#include "../Signal.hpp"
#include <string>
#include <sys/types.h>
#include <sys/wait.h>
#include "ClientRoom.hpp"

using boost::asio::ip::tcp;


class Client {
public:
    Client(boost::asio::io_context& io_context, const std::string& host, const std::string& port)
        : io_context_(io_context), socket_(io_context) {
        tcp::resolver resolver(io_context);
        endpoints_ = resolver.resolve(host, port);
    }

    ~Client() {}

    void start() {
        connect();
    }

private:
    void connect() {
        boost::asio::async_connect(socket_, endpoints_,
            [this](const boost::system::error_code& error, const tcp::endpoint&) {
                if (!error) {
                    std::cout << "[CLIENT] Connecté au serveur." << std::endl;
                    
                    start_input_thread();
                    
                    receive_response();
                } else {
                    std::cerr << "[CLIENT] Erreur de connexion : " << error.message() << std::endl;
                }
            });
    }

    
    void start_input_thread() {
        std::thread([this]() {
            std::string message;
            while (std::getline(std::cin, message)) {
                if (message == "exit") {
                    io_context_.stop();
                    break;
                }
                if (message == "login") {
                    LoginPacket login_packet("Diren", "6164515", "R-Type");
                    auto array_bytes = _p.buildPacket(login_packet);
                    
                    
                    boost::asio::async_write(socket_, boost::asio::buffer(array_bytes),
                        [](const boost::system::error_code& error, std::size_t bytes_transferred) {
                            if (!error) {
                                std::cout << "[CLIENT] Commande 'login' envoyée (" << bytes_transferred << " octets)." << std::endl;
                            } else {
                                std::cerr << "[CLIENT] Erreur d'envoi du login : " << error.message() << std::endl;
                            }
                        });
                }
            }
        }).detach();
    }

    void receive_response() {
        
        auto buffer = std::make_shared<std::vector<uint8_t>>(1024);
        socket_.async_read_some(boost::asio::buffer(*buffer),
            [this, buffer](const boost::system::error_code& error, std::size_t bytes_transferred) {
                if (!error) {
                    auto packets = _p.parsePacket(*buffer);
                    if (packets && packets->getType() == PacketType::ROOMCONNECTION) {
                        auto room = dynamic_cast<RoomPacket *>(packets.get());
                        std::cout << "[CLIENT]: Port de la salle reçu = " << room->port << "." << std::endl;
                        
                        pid_t pid = fork();

                        if (pid == -1) {
                            std::cerr << "Erreur critique de fork()" << std::endl;
                        } 
                        else if (pid == 0) {
                            
                            
                            try {
                                boost::asio::io_context io_game;
                                auto guard = boost::asio::make_work_guard(io_game);

                                ClientRoom client_room(io_game, "127.0.0.1", room->port);

                                std::thread net_thread([&io_game]() {
                                    io_game.run();
                                });

                                
                                client_room.run();

                                
                                std::cout << " ----> [CLIENT ROOM]: La partie est terminée." << std::endl;
                                io_game.stop();
                                if (net_thread.joinable())
                                    net_thread.join();
                                exit(0);
                            } catch (const std::exception& e) {
                                std::cerr << "Exception dans le processus du jeu : " << e.what() << std::endl;
                                exit(1);
                            }
                        }
                        
                        
                        
                    }
                    
                    receive_response();
                } else if (error == boost::asio::error::eof) {
                    std::cout << "[CLIENT] Le serveur HUB a fermé la connexion." << std::endl;
                } else {
                    std::cerr << "[CLIENT] Erreur de lecture : " << error.message() << std::endl;
                }
            });
    }

private:
    boost::asio::io_context& io_context_;
    tcp::socket socket_;
    tcp::resolver::results_type endpoints_;
    PacketsManager _p;
    SIGNAL::SIGNAL_LOOP _s;
};

int main(int ac, char** av) {
    if (ac != 3) {
        std::cerr << "Usage: ./r-type_client <ip> <port>" << std::endl;
        return 84;
    }

    try {
        boost::asio::io_context io_context;
        Client client(io_context, av[1], av[2]);
        client.start();
        io_context.run();
    }
    catch (std::exception& e) {
        std::cerr << "Exception : " << e.what() << std::endl;
    }

    return 0;
}
