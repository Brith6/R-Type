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
        std::vector<uint8_t> data(sizeof(port));

        // Write the port (2 bytes)
        std::memcpy(data.data(), &port, sizeof(port));

        return data;
    }

    void deserialize(const std::vector<uint8_t>& data) override {
        if (data.size() < sizeof(port))
            throw std::runtime_error("Invalid RoomPacket size");

        // Récupère le port directement
        std::memcpy(&port, data.data(), sizeof(port));
    }
};
#endif /* !ROOMPACKETS_HPP_ */
