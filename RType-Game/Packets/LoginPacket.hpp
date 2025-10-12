/*
** EPITECH PROJECT, 2025
** G-CPP-500-COT-5-1-rtype-2
** File description:
** LoginPacket - Packet de connexion d'un joueur
*/

#ifndef LOGINPACKET_HPP_
#define LOGINPACKET_HPP_

#include "IPacket.hpp"
#include <string>
#include <cstring>

/**
 * @brief Packet envoyé par le client pour se connecter au serveur
 * 
 * Format:
 * [2 bytes: longueur du nom] [N bytes: nom du joueur]
 * 
 * Exemple: "Alice" → [0x05, 0x00, 'A', 'l', 'i', 'c', 'e']
 */
class LoginPacket : public IPacket {
public:
    std::string username;
    
    LoginPacket() = default;
    LoginPacket(const std::string &name) : username(name) {}
    
    PacketType getType() const override { 
        return PacketType::LOGIN; 
    }
    
    std::vector<uint8_t> serialize() const override {
        uint16_t nameLen = username.size();
        std::vector<uint8_t> data(sizeof(nameLen) + nameLen);
        
        // Copier la longueur
        std::memcpy(data.data(), &nameLen, sizeof(nameLen));
        
        // Copier le nom
        std::memcpy(data.data() + sizeof(nameLen), 
                    username.data(), nameLen);
        
        return data;
    }
    
    void deserialize(const std::vector<uint8_t> &data) override {
        uint16_t nameLen;
        std::memcpy(&nameLen, data.data(), sizeof(nameLen));
        
        username.assign(
            reinterpret_cast<const char*>(data.data() + sizeof(nameLen)), 
            nameLen
        );
    }
};

#endif /* !LOGINPACKET_HPP_ */
