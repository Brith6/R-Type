    /*
** EPITECH PROJECT, 2025
** Rebirth [WSL: Ubuntu]
** File description:
** server
*/

#ifndef SERVER_HPP_
#define SERVER_HPP_
#include <iostream>
#include <typeindex>
#include <iostream>
#include <vector>
#include <algorithm>
#include <optional>
#include <deque>
#include <map>
#include <functional>
#include <memory>
#include <unordered_map>
#include <functional>
#include <SFML/Graphics.hpp>
#include <dlfcn.h>
#include <boost/asio.hpp>
#include <boost/thread/thread_pool.hpp>
#include <boost/lockfree/queue.hpp>
#include <mutex>
#include <memory>
#include <queue>
#include <zlib.h>
#include <lz4frame.h>
#include <unordered_map>
#include "RoomManager.hpp"

// Forward declarations
class LobbyPacket;

class ServerHub {
    public:
        ServerHub(boost::asio::io_context &io, short port);
        ~ServerHub();
        void start();
        void stop();
        void run();
        void startAccept();
        void handleAccept(std::shared_ptr<boost::asio::ip::tcp::socket> socket);
        void handleWrite(std::shared_ptr<boost::asio::ip::tcp::socket> socket, std::vector<uint8_t> buffer, std::size_t bytes_transferred);
        void handleRead(std::shared_ptr<boost::asio::ip::tcp::socket> socket);
        virtual void Rx();
        virtual void Tx();
    private:
        void handleLobbyPacket(std::shared_ptr<boost::asio::ip::tcp::socket> socket,
                          LobbyPacket* packet);
        struct RoomSlot {
            std::size_t roomIdx;      // RoomManager index
            unsigned short port;      // UDP port of the room
            std::size_t assigned;     // Number of clients assigned via hub
            std::string game;         // Game name for segregation
        };
        static constexpr std::size_t MAX_ROOM_PLAYERS = 4;
        boost::asio::io_context &_io;
        boost::asio::ip::tcp::acceptor _acceptor;
        short _port;
        std::vector<u_int8_t> _buffer;
        RoomMangager _r;
        PacketsManager _p;
        SIGNAL::SIGNAL_LOOP _s;
        struct client {
            std::string name;
            std::string password;
            std::string game;
        };
        std::vector<client> _list_client;
        std::size_t _idx;
    std::vector<RoomSlot> _rooms; // Track existing rooms and occupancy
        // boost::asio::ip::tcp::socket _extern_socket;
};

#endif /* !SERVER_HPP_ */
