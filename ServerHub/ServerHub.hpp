/*
** EPITECH PROJECT, 2025
** G-CPP-500-COT-5-1-rtype-2 [WSL: Ubuntu]
** File description:
** TCPServerHub
*/

#ifndef ServerHub_HPP_
#define ServerHub_HPP_
#include "ServerHub.hpp"
#include "../Include/R-Type.hpp"

class IServer {
    public:
        virtual void start() = 0;
        virtual void run() = 0;
        virtual void stop() = 0;
        virtual ~IServer() = default;
};

// class AServer : public IServer {
//     public:
//         virtual void start();
//         virtual void run();
//         virtual void stop();
//         void startAccept();
//         void handleAccept();
//     private:
// };

class TCPServerHub : public IServer {
    public:
        TCPServerHub(boost::asio::io_context &io, short port);
        ~TCPServerHub();
        virtual void start();
        virtual void run();
        virtual void stop();
        void startAccept();
        void handleAccept(std::shared_ptr<boost::asio::ip::tcp::socket> socket);
        void handleWrite(std::shared_ptr<boost::asio::ip::tcp::socket> socket, std::vector<u_int8_t> buffer, std::size_t bytes_transferred);
        void handleAuthentification(TCPServerHub &instance, std::shared_ptr<boost::asio::ip::tcp::socket> &socket, std::vector<u_int8_t> &buffer);
    protected:
        boost::asio::io_context &_io;
        boost::asio::ip::tcp::acceptor _acceptor;
        short _port;
        std::vector<u_int8_t> _buffer;
        std::map<communication::typePacket, std::function<void(TCPServerHub &, std::shared_ptr<boost::asio::ip::tcp::socket> &, std::vector<u_int8_t> &)>> _systems;                                                                                                                                                                                                                         
};

#endif /* !ServerHub_HPP_ */
