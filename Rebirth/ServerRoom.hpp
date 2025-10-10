/*
** EPITECH PROJECT, 2025
** Rebirth [WSL: Ubuntu]
** File description:
** ServerRoom
*/

#ifndef SERVERROOM_HPP_
#define SERVERROOM_HPP_
#include <boost/asio.hpp>
#include <boost/thread/thread_pool.hpp>
#include <boost/lockfree/queue.hpp>
#include <mutex>
#include <memory>
#include <vector>
#include <queue>
#include <zlib.h>
#include <lz4frame.h>
#include <unordered_map>
#include <iostream>
#include <optional>
#include <boost/asio.hpp>
#include <boost/thread/thread_pool.hpp>
#include <boost/lockfree/queue.hpp>

std::vector<u_int8_t> xor_crypt(const std::vector<u_int8_t> &input, u_int8_t seed = 0xAA);
std::vector<u_int8_t> compress_lz4(const std::vector<u_int8_t> &input);
std::vector<u_int8_t> decompress_lz4(const std::vector<u_int8_t> &input);

class Spawn {
    public:
        Spawn();
        ~Spawn() = default;
        std::size_t SpawnObject();
    protected:
        std::size_t _idx;
        std::vector<std::size_t> _free_idx;
};

class ServerRoom : public Spawn {
    public:
        ServerRoom(std::size_t idx, boost::asio::io_context &io, short port, std::size_t worker_threads);
        ~ServerRoom();
        void AddClient(boost::asio::ip::udp::endpoint ep_client);
        void RemoveSpecificClient(std::size_t idx);
        void RemoveAllClient();
        void Rx();
        void Tx();
    protected:
    private:
        boost::asio::io_context &_io;
        boost::asio::thread_pool _pool;
        boost::asio::ip::udp::socket _socket;
        boost::asio::strand<boost::asio::io_context::executor_type> _strand;
        std::vector<std::optional<boost::asio::ip::udp::endpoint>> _clients;
        struct clientPackets {
            boost::asio::ip::udp::endpoint endpoint;
            std::vector<std::vector<u_int8_t>> entitiesData;
        };
        std::vector<clientPackets> _client_packets;
};

#endif /* !SERVERROOM_HPP_ */
