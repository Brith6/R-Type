/*
** EPITECH PROJECT, 2025
** G-CPP-500-COT-5-1-rtype-2
** File description:
** LoginPacket - Packet de connexion d'un joueur
*/

#include "LoginPacket.hpp"

std::vector<uint8_t> LoginPacket::serialize() const {
    uint16_t nameLen = username.size();
    std::vector<uint8_t> data(sizeof(nameLen) + nameLen);

    // Copier la longueur
    std::memcpy(data.data(), &nameLen, sizeof(nameLen));

    // Copier le nom
    std::memcpy(data.data() + sizeof(nameLen),
        username.data(), nameLen);

    return data;
}

void LoginPacket::deserialize(const std::vector<uint8_t> &data) {
    uint16_t nameLen;
    std::memcpy(&nameLen, data.data(), sizeof(nameLen));

    username.assign(
        reinterpret_cast<const char*>(data.data() + sizeof(nameLen)),
        nameLen
    );
}