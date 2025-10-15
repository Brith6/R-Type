/*
** EPITECH PROJECT, 2025
** Rebirth [WSL: Ubuntu]
** File description:
** Packets
*/

#ifndef PACKETS_HPP_
#include <vector>
#include <cstdint>
#include <cstring>
#include <iostream>
#include "../RType-Game/Packets/IPacket.hpp"

class LoginPacket : public IPacket {
public:
    std::string username;
    std::string password;
    std::string game;

    LoginPacket() = default;
    LoginPacket(const std::string &name, const std::string &pass, const std::string &g) : username(name), password(pass), game(g)
    {
        return;
    }
    PacketType getType() const override {
        return PacketType::LOGIN;
    }
    std::vector<uint8_t> serialize() const override {
        uint16_t nameLen = username.size();
        uint16_t passwordLen = password.size();
        uint16_t gameLen = game.size();

        std::vector<uint8_t> data;
        data.reserve(6 + nameLen + passwordLen + gameLen); // 3 x uint16_t = 6 bytes

        auto append = [&](const std::string& str) {
            uint16_t len = str.size();
            data.insert(data.end(), reinterpret_cast<uint8_t*>(&len), reinterpret_cast<uint8_t*>(&len) + sizeof(len));
            data.insert(data.end(), str.begin(), str.end());
        };

        append(username);
        append(password);
        append(game);

        return data;
    }

    void deserialize(const std::vector<uint8_t>& data) override {
        size_t offset = 0;

        auto extract = [&](std::string& out) {
            uint16_t len;
            std::memcpy(&len, data.data() + offset, sizeof(len));
            offset += sizeof(len);
            out.assign(reinterpret_cast<const char*>(data.data() + offset), len);
            offset += len;
        };

        extract(username);
        extract(password);
        extract(game);
    }
};

#endif /* !PACKETS_HPP_ */
