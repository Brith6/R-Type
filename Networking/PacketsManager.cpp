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
#include <cstring>

std::vector<u_int8_t> xor_crypt(const std::vector<u_int8_t> &input, u_int8_t seed = 0xAA);
std::vector<u_int8_t> compress_lz4(const std::vector<u_int8_t> &input);
std::vector<u_int8_t> decompress_lz4(const std::vector<u_int8_t> &input);

PacketsManager::PacketsManager()
{
    _factory.registerPacket<LoginPacket>();
    _factory.registerPacket<RoomPacket>();
    _factory.registerPacket<GameStatePacket>();
    _factory.registerPacket<InputPacket>();
    _factory.registerPacket<PingPacket>();
    _factory.registerPacket<PongPacket>();
}

PacketsManager::~PacketsManager()
{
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
    return buffer;
}

std::unique_ptr<IPacket> PacketsManager::parsePacket(std::vector<uint8_t> &data)
{
    data = xor_crypt(data);
    data = decompress_lz4(data);
    if (data.size() < 3)
        return nullptr;

    uint8_t type = data[0];
    uint16_t size;

    std::memcpy(&size, data.data() + 1, sizeof(size));
    if (data.size() < 3 + size)
        return nullptr;

    std::vector<uint8_t> payload(data.begin() + 3, data.begin() + 3 + size);
    auto packet = _factory.createPacket(type);

    if (packet)
        packet->deserialize(payload);
    return packet;
}
