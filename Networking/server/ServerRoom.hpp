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
#include <thread>
#include <atomic>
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
#include "../PacketsManager.hpp"
#include <dlfcn.h>
#include "../../RType-Game/Packets/InstanceGame.hpp"
#include "../../RType-Game/Packets/IPacket.hpp"
#include "../../RType-Game/Packets/GameStatePacket.hpp"
#include "../../RType-Game/Packets/InputPacket.hpp"
#include "../../RType-Game/GameServer.hpp"

std::vector<uint8_t> xor_crypt(const std::vector<uint8_t> &input, uint8_t seed = 0xAA);
std::vector<uint8_t> compress_lz4(const std::vector<uint8_t> &input);
std::vector<uint8_t> decompress_lz4(const std::vector<uint8_t> &input);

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
        void start();  // Call this after construction to begin receiving packets
        void AddClient(boost::asio::ip::udp::endpoint ep_client);
        void RemoveSpecificClient(std::size_t idx);
        void RemoveAllClient();
        unsigned short getPort() const;
        void process_packet(std::vector<u_int8_t> data, boost::asio::ip::udp::endpoint client_ep);
        void Rx();
        void Tx();
        // Game loop controls
        void run();
        void startLoop();
        void stopLoop();
    protected:
    private:
        boost::asio::io_context &_io;
        boost::asio::thread_pool _pool;
        boost::asio::ip::udp::socket _socket;
        std::vector<uint8_t> _buffer;
        std::vector<uint8_t> _save_buffer;
        boost::asio::strand<boost::asio::io_context::executor_type> _strand;
        std::vector<std::optional<boost::asio::ip::udp::endpoint>> _clients;
        
        // Client tracking info for sequence validation and timeout
        struct ClientInfo {
            boost::asio::ip::udp::endpoint endpoint;
            uint32_t lastSequenceNumber{0};
            std::chrono::steady_clock::time_point lastHeartbeat;
            uint32_t duplicateCount{0};
            uint32_t outOfOrderCount{0};
            bool readyToStart{false};  // AJOUT: flag pour savoir si le joueur est prêt
        };
        std::unordered_map<uint8_t, ClientInfo> _clientsInfo;
        
        struct clientPackets {
            boost::asio::ip::udp::endpoint endpoint;
            std::vector<std::vector<uint8_t>> entitiesData;
        };
        std::vector<clientPackets> _client_packets;
        boost::asio::ip::udp::endpoint _remote_endpoint;
        PacketsManager _manager;
    unsigned short _port;
        std::atomic<bool> _running{false};
        std::thread _gameLoopThread;
        std::unique_ptr<GameServer> _game;
        // Frame counter for GameState snapshots
        uint32_t _frame{0};
    // Start conditions
    bool _started{false};
    std::size_t _minPlayers{2};
    // Room identity (do not reuse Spawn::_idx for this!)
    std::size_t _roomIndex{0};
};

#endif /* !SERVERROOM_HPP_ */
