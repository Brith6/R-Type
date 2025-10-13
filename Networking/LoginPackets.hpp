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
    std::vector<uint8_t> serialize() const override
    {
        uint16_t nameLen = username.size();
        uint16_t passwordLen = password.size();
        uint16_t gameLen = game.size();
        std::vector<uint8_t> data(sizeof(nameLen) + nameLen + sizeof(passwordLen) + passwordLen + sizeof(nameLen) + nameLen);

        std::memcpy(data.data(), &nameLen, sizeof(nameLen));
        std::memcpy(data.data() + sizeof(nameLen), username.data(), nameLen);
        return data;
    }
    void deserialize(const std::vector<uint8_t> &data) override {
        uint16_t nameLen;
        std::memcpy(&nameLen, data.data(), sizeof(nameLen));
        username.assign(reinterpret_cast<const char*>(data.data() + sizeof(nameLen)), nameLen);
    }
};
#endif /* !PACKETS_HPP_ */
