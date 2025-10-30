/*
** EPITECH PROJECT, 2025
** G-CPP-500-COT-5-1-rtype-2
** File description:
** InputPacket - Packet contenant les inputs du joueur
*/

#include "InputPacket.hpp"

std::vector<uint8_t> InputPacket::serialize() const {
    std::vector<uint8_t> data(9);  // 4 + 1 + 4 bytes

    // Player ID
    std::memcpy(data.data(), &playerId, sizeof(playerId));

    // Bitfield des touches (1 byte)
    uint8_t inputs = 0;
    if (moveUp)    inputs |= 0x01;
    if (moveDown)  inputs |= 0x02;
    if (moveLeft)  inputs |= 0x04;
    if (moveRight) inputs |= 0x08;
    if (shoot)     inputs |= 0x10;
    data[4] = inputs;

    // Sequence
    std::memcpy(data.data() + 5, &sequence, sizeof(sequence));

    return data;
}

void InputPacket::deserialize(const std::vector<uint8_t> &data) {
    // Validate input size (expecting at least 9 bytes: 4 + 1 + 4)
    if (data.size() < 9) {
        // Defensive: avoid reading out-of-bounds and leave packet in a safe default state
        playerId = 0;
        moveUp = moveDown = moveLeft = moveRight = shoot = false;
        sequence = 0;
        return;
    }

    // Player ID
    std::memcpy(&playerId, data.data(), sizeof(playerId));

    // Bitfield
    uint8_t inputs = data[4];
    moveUp    = (inputs & 0x01) != 0;
    moveDown  = (inputs & 0x02) != 0;
    moveLeft  = (inputs & 0x04) != 0;
    moveRight = (inputs & 0x08) != 0;
    shoot     = (inputs & 0x10) != 0;

    // Sequence
    std::memcpy(&sequence, data.data() + 5, sizeof(sequence));
}