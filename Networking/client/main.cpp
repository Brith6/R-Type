#include <iostream>
#include <boost/asio.hpp>
#include <boost/bind/bind.hpp>
#include <thread>
#include <mutex>
#include "../PacketsFactory.hpp"
#include "../LoginPackets.hpp"
#include "../PacketsManager.hpp"
#include "../Signal.hpp"

using boost::asio::ip::tcp;

class Client {
public:
    Client(boost::asio::io_context& io_context, const std::string& host, const std::string& port)
        : io_context_(io_context), socket_(io_context) {
        tcp::resolver resolver(io_context);
        endpoints_ = resolver.resolve(host, port);
    }

    void start() {
        connect();
    }

private:
    void connect() {
        boost::asio::async_connect(socket_, endpoints_,
            [this](const boost::system::error_code& error, const tcp::endpoint&) {
                if (!error) {
                    std::cout << "[CLIENT] Connecté au serveur." << std::endl;
                    receive_response();
                    start_input_thread(); // Lancer la boucle d’envoi
                } else {
                    std::cerr << "[CLIENT] Erreur de connexion : " << error.message() << std::endl;
                }
            });
    }

    void start_input_thread() {
        std::thread([this]() {
            while (true) {
                std::string message;
                std::getline(std::cin, message);
                if (message == "exit")
                    break;
                if (message == "login") {
                    LoginPacket *login = new LoginPacket("Diren", "6164515", "R-Type");
                    auto array_bytes = _p.buildPacket(*login);
                    auto msg = std::make_shared<std::vector<uint8_t>>(array_bytes);
                    boost::asio::post(io_context_, [this, msg]() {
                        boost::asio::async_write(socket_, boost::asio::buffer(*msg),
                            [this, msg](const boost::system::error_code& error, std::size_t bytes_transferred) {
                                if (!error) {
                                    std::cout << "[CLIENT] Message envoyé (" << bytes_transferred << " octets)." << std::endl;
                                } else {
                                    std::cerr << "[CLIENT] Erreur d'envoi : " << error.message() << std::endl;
                                }
                            });
                    });
                    continue;
                }
                send_message(message);
            }
            socket_.close();
        }).detach();
    }

    void send_message(const std::string& message) {
        auto msg = std::make_shared<std::string>(message);
        boost::asio::post(io_context_, [this, msg]() {
            boost::asio::async_write(socket_, boost::asio::buffer(*msg),
                [this, msg](const boost::system::error_code& error, std::size_t bytes_transferred) {
                    if (!error) {
                        std::cout << "[CLIENT] Message envoyé (" << bytes_transferred << " octets)." << std::endl;
                    } else {
                        std::cerr << "[CLIENT] Erreur d'envoi : " << error.message() << std::endl;
                    }
                });
        });
    }

    void receive_response() {
        socket_.async_read_some(boost::asio::buffer(buffer_),
            [this](const boost::system::error_code& error, std::size_t bytes_transferred) {
                if (!error) {

                    std::string message(buffer_.data(), bytes_transferred);
                    std::cout << "[CLIENT] Message reçu : " << message << std::endl;
                    receive_response(); // 🔁 Recommencer à écouter
                } else if (error == boost::asio::error::eof) {
                    std::cout << "[CLIENT] Serveur fermé la connexion." << std::endl;
                } else {
                    std::cerr << "[CLIENT] Erreur de lecture : " << error.message() << std::endl;
                }
            });
    }

private:
    boost::asio::io_context& io_context_;
    tcp::socket socket_;
    tcp::resolver::results_type endpoints_;
    std::array<char, 1024> buffer_;
    PacketsManager _p;
};

int main(int ac, char** av) {
    if (ac != 3) {
        std::cerr << "Usage: ./client <ip> <port>" << std::endl;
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
