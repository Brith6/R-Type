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

enum state {
    normal = 0,
    banned = 1,
    suspended = 2
};
struct AuthToken {
    uint64_t user_id;
    uint64_t timestamp;
    uint32_t session_id;
    char signature[32];
};

struct client {
    std::string name;
    std::string password;
    bool have_tokens;
    AuthToken tokens;
    state s;

};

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
        void handleWrite(std::shared_ptr<boost::asio::ip::tcp::socket> socket, std::shared_ptr<std::vector<u_int8_t>> buffer, std::size_t bytes_transferred);
    protected:
        boost::asio::io_context &_io;
        boost::asio::ip::tcp::acceptor _acceptor;
        short _port;                                                                                                                                                                                                                                                
};

#endif /* !ServerHub_HPP_ */
