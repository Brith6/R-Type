/*
** EPITECH PROJECT, 2025
** G-CPP-500-COT-5-1-rtype-2
** File description:
** SpawnPacket - Implementation
*/

#include "SpawnPacket.hpp"

SpawnPacket::SpawnPacket()
    : entityID(0), entityType(EntityType::PLAYER), 
      posX(0.0f), posY(0.0f), ownerPlayerID(0)
{
}

SpawnPacket::SpawnPacket(uint32_t id, EntityType type, float x, float y, uint8_t owner)
    : entityID(id), entityType(type), posX(x), posY(y), ownerPlayerID(owner)
{
}

std::vector<uint8_t> SpawnPacket::serialize() const
{
    std::vector<uint8_t> data;
    data.reserve(14);

    // Entity ID (4 bytes)
    data.insert(data.end(), reinterpret_cast<const uint8_t*>(&entityID),
                reinterpret_cast<const uint8_t*>(&entityID) + sizeof(entityID));

    // Entity type (1 byte)
    data.push_back(static_cast<uint8_t>(entityType));

    // Position X (4 bytes)
    data.insert(data.end(), reinterpret_cast<const uint8_t*>(&posX),
                reinterpret_cast<const uint8_t*>(&posX) + sizeof(posX));

    // Position Y (4 bytes)
    data.insert(data.end(), reinterpret_cast<const uint8_t*>(&posY),
                reinterpret_cast<const uint8_t*>(&posY) + sizeof(posY));

    // Owner player ID (1 byte)
    data.push_back(ownerPlayerID);

    return data;
}

void SpawnPacket::deserialize(const std::vector<uint8_t>& data)
{
    if (data.size() < 14) {
        std::cerr << "[SPAWN] Invalid SpawnPacket size: " << data.size() << std::endl;
        return;
    }

    size_t offset = 0;

    // Entity ID
    std::memcpy(&entityID, data.data() + offset, sizeof(entityID));
    offset += sizeof(entityID);

    // Entity type
    entityType = static_cast<EntityType>(data[offset++]);

    // Position X
    std::memcpy(&posX, data.data() + offset, sizeof(posX));
    offset += sizeof(posX);

    // Position Y
    std::memcpy(&posY, data.data() + offset, sizeof(posY));
    offset += sizeof(posY);

    // Owner player ID
    ownerPlayerID = data[offset];
}
