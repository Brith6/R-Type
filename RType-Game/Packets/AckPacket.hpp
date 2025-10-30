/*
** EPITECH PROJECT, 2025
** G-CPP-500-COT-5-1-rtype-2
** File description:
** AckPacket - Acknowledgment packet for reliable delivery
*/

#ifndef ACKPACKET_HPP_
#define ACKPACKET_HPP_

#include "IPacket.hpp"
#include <cstring>
#include <iostream>

/**
 * @brief Packet d'acknowledgment pour confirmer réception
 * 
 * Envoyé par le destinataire pour confirmer qu'il a bien reçu
 * un packet critique (SPAWN, DESTROY, etc.)
 */
class AckPacket : public IPacket {
public:
    uint32_t ackSequenceNumber; // Sequence number du packet acknowledgé
    PacketType ackPacketType;   // Type du packet acknowledgé

    AckPacket();
    AckPacket(uint32_t seqNum, PacketType type);

    PacketType getType() const override {
        return PacketType::ACK;
    }

    std::vector<uint8_t> serialize() const override;
    void deserialize(const std::vector<uint8_t>& data) override;
};

#endif /* !ACKPACKET_HPP_ */
