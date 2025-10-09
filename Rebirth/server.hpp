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

class IServer {
    public:
        virtual void start() = 0;
        virtual void run() = 0;
        virtual void stop() = 0;
        virtual ~IServer() = default;
};

class TCPServerHub : public IServer {
    public:
        TCPServerHub(boost::asio::io_context &io, short port);
    private:
        boost::asio::io_context &_io;
        short _port;
    protected:
};

#endif /* !SERVER_HPP_ */
