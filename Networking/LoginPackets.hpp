/*
** EPITECH PROJECT, 2025
** Rebirth [WSL: Ubuntu]
** File description:
** Packets
*/

#ifndef LOGINPACKETS_HPP_
#define LOGINPACKETS_HPP_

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

class LoginResponsePacket : public IPacket {
public:
    uint8_t playerID;
    bool success;
    std::string message; // "Welcome!" or "Login failed"

    LoginResponsePacket() : playerID(0), success(false) {}
    LoginResponsePacket(uint8_t id, bool s, const std::string &msg) 
        : playerID(id), success(s), message(msg) {}

    PacketType getType() const override {
        return PacketType::LOGIN_RESPONSE;
    }

    std::vector<uint8_t> serialize() const override {
        std::vector<uint8_t> data;
        
        // playerID (1 byte)
        data.push_back(playerID);

        // success flag (1 byte)
        data.push_back(success ? 1 : 0);

        // message length (2 bytes) + message
        uint16_t msgLen = message.size();
        
        // Push message length as two bytes
        data.push_back(static_cast<uint8_t>(msgLen & 0xFF));
        data.push_back(static_cast<uint8_t>((msgLen >> 8) & 0xFF));
        
        // Push message bytes
        for (unsigned char c : message) {
            data.push_back(c);
        }

        return data;
    }

    void deserialize(const std::vector<uint8_t>& data) override {
        if (data.size() < 4) return; // Minimum: 1 + 1 + 2 bytes

        size_t offset = 0;

        // playerID
        playerID = data[offset++];

        // success flag
        success = (data[offset++] != 0);

        // message
        uint16_t msgLen;
        std::memcpy(&msgLen, data.data() + offset, sizeof(msgLen));
        offset += sizeof(msgLen);

        if (offset + msgLen <= data.size()) {
            message.assign(reinterpret_cast<const char*>(data.data() + offset), msgLen);
        }
    }
};

#endif /* !LOGINPACKETS_HPP_ */
