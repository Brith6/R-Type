/*
** EPITECH PROJECT, 2025
** Networking [WSL: Ubuntu]
** File description:
** RoomPackets
*/

#ifndef ROOMPACKETS_HPP_
#define ROOMPACKETS_HPP_

#include <vector>
#include <cstdint>
#include <cstring>
#include <iostream>
#include "../RType-Game/Packets/IPacket.hpp"


class RoomPacket : public IPacket {
public:
    unsigned short port;

    RoomPacket() : port(0) {}
    RoomPacket(unsigned short p) : port(p) {}
    ~RoomPacket() override = default;

    PacketType getType() const override {
        return PacketType::ROOMCONNECTION;
    }

    std::vector<uint8_t> serialize() const override {
        std::vector<uint8_t> data(sizeof(PacketType) + sizeof(port));

        // 1. Écrire le type du packet
        data[0] = static_cast<uint8_t>(getType());

        // 2. Écrire le port (2 octets)
        std::memcpy(data.data() + sizeof(PacketType), &port, sizeof(port));

        return data;
    }

    void deserialize(const std::vector<uint8_t>& data) override {
        if (data.size() < sizeof(PacketType) + sizeof(port))
            throw std::runtime_error("Invalid RoomPacket size");

        // On récupère le port
        std::memcpy(&port, data.data() + sizeof(PacketType), sizeof(port));
    }
};
#endif /* !ROOMPACKETS_HPP_ */
