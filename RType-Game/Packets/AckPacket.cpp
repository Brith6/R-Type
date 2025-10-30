/*
** EPITECH PROJECT, 2025
** G-CPP-500-COT-5-1-rtype-2
** File description:
** AckPacket - Implementation
*/

#include "AckPacket.hpp"

AckPacket::AckPacket() : ackSequenceNumber(0), ackPacketType(PacketType::ERROR_PACKET)
{
}

AckPacket::AckPacket(uint32_t seqNum, PacketType type)
    : ackSequenceNumber(seqNum), ackPacketType(type)
{
}

std::vector<uint8_t> AckPacket::serialize() const
{
    std::vector<uint8_t> data;
    data.reserve(5);

    // Sequence number (4 bytes)
    data.insert(data.end(), reinterpret_cast<const uint8_t*>(&ackSequenceNumber),
                reinterpret_cast<const uint8_t*>(&ackSequenceNumber) + sizeof(ackSequenceNumber));

    // Packet type (1 byte)
    data.push_back(static_cast<uint8_t>(ackPacketType));

    return data;
}

void AckPacket::deserialize(const std::vector<uint8_t>& data)
{
    if (data.size() < 5) {
        std::cerr << "[ACK] Invalid ACK packet size: " << data.size() << std::endl;
        return;
    }

    size_t offset = 0;

    // Sequence number
    std::memcpy(&ackSequenceNumber, data.data() + offset, sizeof(ackSequenceNumber));
    offset += sizeof(ackSequenceNumber);

    // Packet type
    ackPacketType = static_cast<PacketType>(data[offset]);
}
