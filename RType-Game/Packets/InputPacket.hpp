/*
** EPITECH PROJECT, 2025
** G-CPP-500-COT-5-1-rtype-2
** File description:
** InputPacket - Packet contenant les inputs du joueur
*/

#ifndef INPUTPACKET_HPP_
#define INPUTPACKET_HPP_

#include "IPacket.hpp"
#include <cstring>

/**
 * @brief Packet envoyé par le client pour transmettre ses inputs
 * 
 * Format (5 bytes):
 * [1 byte: type = INPUT]
 * [4 bytes: playerId]
 * [1 byte: bitfield des touches]
 *   bit 0: moveUp
 *   bit 1: moveDown
 *   bit 2: moveLeft
 *   bit 3: moveRight
 *   bit 4: shoot
 * [4 bytes: sequence number]
 */
class InputPacket : public IPacket {
public:
    uint32_t playerId;
    bool moveUp;
    bool moveDown;
    bool moveLeft;
    bool moveRight;
    bool shoot;
    uint32_t sequence;  // Pour détecter les pertes de packets

    InputPacket() 
        : playerId(0), moveUp(false), moveDown(false), 
          moveLeft(false), moveRight(false), shoot(false), sequence(0) {}
    
    PacketType getType() const override { 
        return PacketType::INPUT; 
    }
    
    std::vector<uint8_t> serialize() const override;
    void deserialize(const std::vector<uint8_t> &data) override;
};

#endif /* !INPUTPACKET_HPP_ */
