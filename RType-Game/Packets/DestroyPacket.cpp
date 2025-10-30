/*
** EPITECH PROJECT, 2025
** G-CPP-500-COT-5-1-rtype-2
** File description:
** DestroyPacket - Implementation
*/

#include "DestroyPacket.hpp"

DestroyPacket::DestroyPacket()
    : entityID(0), reason(DestroyReason::TIMEOUT), killerEntityID(0)
{
}

DestroyPacket::DestroyPacket(uint32_t id, DestroyReason r, uint32_t killer)
    : entityID(id), reason(r), killerEntityID(killer)
{
}

std::vector<uint8_t> DestroyPacket::serialize() const
{
    std::vector<uint8_t> data;
    data.reserve(9);

    // Entity ID (4 bytes)
    data.insert(data.end(), reinterpret_cast<const uint8_t*>(&entityID),
                reinterpret_cast<const uint8_t*>(&entityID) + sizeof(entityID));

    // Destroy reason (1 byte)
    data.push_back(static_cast<uint8_t>(reason));

    // Killer entity ID (4 bytes)
    data.insert(data.end(), reinterpret_cast<const uint8_t*>(&killerEntityID),
                reinterpret_cast<const uint8_t*>(&killerEntityID) + sizeof(killerEntityID));

    return data;
}

void DestroyPacket::deserialize(const std::vector<uint8_t>& data)
{
    if (data.size() < 9) {
        std::cerr << "[DESTROY] Invalid DestroyPacket size: " << data.size() << std::endl;
        return;
    }

    size_t offset = 0;

    // Entity ID
    std::memcpy(&entityID, data.data() + offset, sizeof(entityID));
    offset += sizeof(entityID);

    // Destroy reason
    reason = static_cast<DestroyReason>(data[offset++]);

    // Killer entity ID
    std::memcpy(&killerEntityID, data.data() + offset, sizeof(killerEntityID));
}
