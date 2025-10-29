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
#include <map>
#include <chrono>
#include <zlib.h>
#include <lz4frame.h>
#include <unordered_map>
#include <iostream>
#include <optional>
#include <boost/asio.hpp>
#include <boost/thread/thread_pool.hpp>
#include <boost/lockfree/queue.hpp>
#include "../PacketsManager.hpp"
#include <dlfcn.h>
#include "../../RType-Game/Packets/InstanceGame.hpp"
#include "../../RType-Game/Packets/IPacket.hpp"
#include "../../RType-Game/Packets/GameStatePacket.hpp"
#include "../../RType-Game/Packets/InputPacket.hpp"
#include "../../RType-Game/Packets/PingPacket.hpp"
#include "../../RType-Game/Packets/PongPacket.hpp"
#include "../../RType-Game/Packets/RTypeGame.hpp"

std::vector<uint8_t> xor_crypt(const std::vector<uint8_t> &input, uint8_t seed = 0xAA);
std::vector<uint8_t> compress_lz4(const std::vector<uint8_t> &input);
std::vector<uint8_t> decompress_lz4(const std::vector<uint8_t> &input);

struct ClientInfo {
    boost::asio::ip::udp::endpoint endpoint;
    uint8_t playerId;
    uint32_t lastSequence;
    std::chrono::steady_clock::time_point lastActivity;
    float rtt;  // Round-Trip Time en ms
    
    ClientInfo(const boost::asio::ip::udp::endpoint& ep, uint8_t id)
        : endpoint(ep)
        , playerId(id)
        , lastSequence(0)
        , lastActivity(std::chrono::steady_clock::now())
        , rtt(0.0f)
    {}
};

class Spawn {
    public:
        Spawn();
        ~Spawn() = default;
        std::size_t SpawnObject();
    protected:
        std::size_t _idx;
        std::vector<std::size_t> _free_idx;
};

class ServerRoom : public std::enable_shared_from_this<ServerRoom>, Spawn {
    public:
        ServerRoom(std::size_t idx, boost::asio::io_context &io, short port, std::size_t worker_threads);
        ~ServerRoom();
        void AddClient(boost::asio::ip::udp::endpoint ep_client);
        void RemoveSpecificClient(std::size_t idx);
        void RemoveAllClient();
        unsigned short getPort() const;
        void process_packet(std::vector<u_int8_t> data, boost::asio::ip::udp::endpoint client_ep);
        void Rx();
        void Tx();
        
        // Nouvelles méthodes pour gérer les clients
        uint8_t addClient(const boost::asio::ip::udp::endpoint& endpoint);
        void removeClient(uint8_t playerId);
        void updateClientActivity(uint8_t playerId);
        void cleanupInactiveClients();
    protected:
    private:
        boost::asio::io_context &_io;
        boost::asio::thread_pool _pool;
        boost::asio::ip::udp::socket _socket;
        std::vector<uint8_t> _buffer;
        std::vector<uint8_t> _save_buffer;
        boost::asio::strand<boost::asio::io_context::executor_type> _strand;
        
        // Gestion des clients
        std::map<uint8_t, ClientInfo> _clients;  // playerId -> ClientInfo
        uint8_t _next_player_id;
        std::mutex _clients_mutex;
        
        PacketsManager _manager;
        unsigned short _port;
        graphics::IGraphicsBackend* _backend;
        std::unique_ptr<InstanceGame> _instance_game;
        std::map<uint8_t, uint32_t> _last_sequence;
        
        uint32_t _frame_count;
};

#endif /* !SERVERROOM_HPP_ */
