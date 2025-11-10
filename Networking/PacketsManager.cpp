/*
** EPITECH PROJECT, 2025
** Rebirth [WSL: Ubuntu]
** File description:
** PacketsManager
*/

#include "PacketsManager.hpp"
#include "LoginPackets.hpp"
#include "RoomPackets.hpp"
#include "../RType-Game/Packets/GameStatePacket.hpp"
#include "../RType-Game/Packets/InputPacket.hpp"
#include "../RType-Game/Packets/PingPacket.hpp"
#include "../RType-Game/Packets/PongPacket.hpp"
#include "../RType-Game/Packets/AckPacket.hpp"
#include "../RType-Game/Packets/SpawnPacket.hpp"
#include "../RType-Game/Packets/DestroyPacket.hpp"
#include "../RType-Game/Packets/LobbyPacket.hpp"
#include "../RType-Game/Packets/StartGamePacket.hpp"
#include "../RType-Game/Packets/ReadyPacket.hpp"
#include <cstring>
#include <iostream>
#include <sstream>
#include <iomanip>

std::vector<u_int8_t> xor_crypt(const std::vector<u_int8_t> &input, u_int8_t seed = 0xAA);
std::vector<u_int8_t> compress_lz4(const std::vector<u_int8_t> &input);
std::vector<u_int8_t> decompress_lz4(const std::vector<u_int8_t> &input);

PacketsManager::PacketsManager()
{
    _factory.registerPacket<LoginPacket>();
    _factory.registerPacket<LoginResponsePacket>();
    _factory.registerPacket<RoomPacket>();
    _factory.registerPacket<GameStatePacket>();
    _factory.registerPacket<InputPacket>();
    _factory.registerPacket<PingPacket>();
    _factory.registerPacket<PongPacket>();
    _factory.registerPacket<AckPacket>();
    _factory.registerPacket<SpawnPacket>();
    _factory.registerPacket<DestroyPacket>();
    _factory.registerPacket<LobbyPacket>();
    _factory.registerPacket<StartGamePacket>();  // packet de synchronisation du démarrage
    _factory.registerPacket<ReadyPacket>();      // packet pour signaler qu'un joueur est prêt
    
    _start_time = std::chrono::steady_clock::now();
}

PacketsManager::~PacketsManager()
{
}

void PacketsManager::recordPacketSent(size_t bytes)
{
    _total_bytes_sent += bytes;
    _packets_sent++;
}

void PacketsManager::recordPacketReceived(size_t bytes)
{
    _total_bytes_received += bytes;
    _packets_received++;
}

void PacketsManager::printStats() const
{
    auto now = std::chrono::steady_clock::now();
    auto uptime = std::chrono::duration_cast<std::chrono::seconds>(now - _start_time).count();
    
    if (uptime == 0) uptime = 1; // Avoid division by zero
    
    float bandwidth_up = _total_bytes_sent / 1024.0f / uptime;
    float bandwidth_down = _total_bytes_received / 1024.0f / uptime;
    float avg_packet_size_sent = _packets_sent > 0 ? _total_bytes_sent / (float)_packets_sent : 0;
    float avg_packet_size_recv = _packets_received > 0 ? _total_bytes_received / (float)_packets_received : 0;
    
    std::cout << "\n╔════════════════════════════════════╗" << std::endl;
    std::cout << "║     NETWORK PERFORMANCE STATS      ║" << std::endl;
    std::cout << "╠════════════════════════════════════╣" << std::endl;
    std::cout << "║ Uptime:           " << std::setw(15) << uptime << "s ║" << std::endl;
    std::cout << "╠════════════════════════════════════╣" << std::endl;
    std::cout << "║ UPLOAD                             ║" << std::endl;
    std::cout << "║   Total bytes:    " << std::setw(15) << _total_bytes_sent << " ║" << std::endl;
    std::cout << "║   Packets sent:   " << std::setw(15) << _packets_sent << " ║" << std::endl;
    std::cout << "║   Bandwidth:      " << std::setw(14) << std::fixed << std::setprecision(2) << bandwidth_up << " KB/s ║" << std::endl;
    std::cout << "║   Avg size:       " << std::setw(14) << std::fixed << std::setprecision(1) << avg_packet_size_sent << " B ║" << std::endl;
    std::cout << "╠════════════════════════════════════╣" << std::endl;
    std::cout << "║ DOWNLOAD                           ║" << std::endl;
    std::cout << "║   Total bytes:    " << std::setw(15) << _total_bytes_received << " ║" << std::endl;
    std::cout << "║   Packets recv:   " << std::setw(15) << _packets_received << " ║" << std::endl;
    std::cout << "║   Bandwidth:      " << std::setw(14) << std::fixed << std::setprecision(2) << bandwidth_down << " KB/s ║" << std::endl;
    std::cout << "║   Avg size:       " << std::setw(14) << std::fixed << std::setprecision(1) << avg_packet_size_recv << " B ║" << std::endl;
    std::cout << "╚════════════════════════════════════╝" << std::endl;
}

PacketsManager::NetworkMetrics PacketsManager::getMetrics() const
{
    NetworkMetrics metrics;
    auto now = std::chrono::steady_clock::now();
    auto uptime = std::chrono::duration_cast<std::chrono::milliseconds>(now - _start_time).count() / 1000.0f;
    
    if (uptime < 0.001f) uptime = 0.001f; // Avoid division by zero
    
    metrics.total_bytes_sent = _total_bytes_sent;
    metrics.total_bytes_received = _total_bytes_received;
    metrics.packets_sent = _packets_sent;
    metrics.packets_received = _packets_received;
    metrics.bandwidth_up_kbps = _total_bytes_sent / 1024.0f / uptime;
    metrics.bandwidth_down_kbps = _total_bytes_received / 1024.0f / uptime;
    metrics.uptime_seconds = uptime;
    metrics.avg_packet_size_sent = _packets_sent > 0 ? _total_bytes_sent / (float)_packets_sent : 0;
    metrics.avg_packet_size_recv = _packets_received > 0 ? _total_bytes_received / (float)_packets_received : 0;
    
    return metrics;
}

std::vector<uint8_t> PacketsManager::buildPacket(const IPacket &packet)
{
    auto payload = packet.serialize();
    uint8_t type = static_cast<uint8_t>(packet.getType());
    uint16_t size = payload.size();

    std::vector<uint8_t> buffer(sizeof(type) + sizeof(size) + payload.size());
    std::memcpy(buffer.data(), &type, sizeof(type));
    std::memcpy(buffer.data() + sizeof(type), &size, sizeof(size));
    std::memcpy(buffer.data() + sizeof(type) + sizeof(size), payload.data(), payload.size());
    buffer = compress_lz4(buffer);
    buffer = xor_crypt(buffer);
    
    // Track metrics
    recordPacketSent(buffer.size());
    
    return buffer;
}

std::unique_ptr<IPacket> PacketsManager::parsePacket(std::vector<uint8_t> &data)
{
    // diagnostic helper: short hex dump
    auto hex_dump = [](const std::vector<uint8_t> &v, size_t maxBytes = 16) {
        std::ostringstream ss;
        ss << std::hex << std::setfill('0');
        size_t limit = std::min(v.size(), maxBytes);
        for (size_t i = 0; i < limit; ++i) {
            ss << std::setw(2) << static_cast<int>(v[i]);
            if (i + 1 < limit) ss << ' ';
        }
        return ss.str();
    };

    try {
        data = xor_crypt(data);
    } catch (const std::exception &e) {
        std::cerr << "[PACKETS_MANAGER] xor_crypt failed: " << e.what()
                  << " raw_size=" << data.size() << "\n";
        return nullptr;
    }

    try {
        data = decompress_lz4(data);
    } catch (const std::exception &e) {
        std::cerr << "[PACKETS_MANAGER] decompress_lz4 failed: " << e.what()
                  << " raw_size(after xor)=" << data.size()
                  << " first_bytes=" << hex_dump(data, 8) << "\n";
        return nullptr;
    }

    if (data.size() < 3) {
        std::cerr << "[PACKETS_MANAGER] parsePacket: data too small after decompression: size=" << data.size()
                  << " first_bytes=" << hex_dump(data, 8) << "\n";
        return nullptr;
    }

    uint8_t type = data[0];
    uint16_t size;

    std::memcpy(&size, data.data() + 1, sizeof(size));
    if (data.size() < 3 + size) {
        std::cerr << "[PACKETS_MANAGER] parsePacket: payload truncated: available=" << data.size()
                  << " expected=" << (3 + size)
                  << " type=" << static_cast<int>(type)
                  << " first_bytes=" << hex_dump(data, 16) << "\n";
        return nullptr;
    }

    std::vector<uint8_t> payload(data.begin() + 3, data.begin() + 3 + size);
    auto packet = _factory.createPacket(type);

    if (!packet) {
        std::cerr << "[PACKETS_MANAGER] Unknown packet type: " << static_cast<int>(type)
                  << " payload_size=" << payload.size() << "\n";
        return nullptr;
    }

    try {
        packet->deserialize(payload);
    } catch (const std::exception &e) {
        std::cerr << "[PACKETS_MANAGER] packet->deserialize threw: " << e.what()
                  << " type=" << static_cast<int>(type)
                  << " payload_first_bytes=" << hex_dump(payload, 16) << "\n";
        return nullptr;
    }
    
    // Track metrics
    recordPacketReceived(data.size());
    
    return packet;
}
