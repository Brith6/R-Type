/*
** EPITECH PROJECT, 2025
** G-CPP-500-COT-5-1-rtype-2
** File description:
** StartGamePacket - Signal pour démarrer le jeu de manière synchronisée
*/

#ifndef STARTGAMEPACKET_HPP_
#define STARTGAMEPACKET_HPP_

#include "IPacket.hpp"
#include <cstring>

/**
 * @brief Packet envoyé par le serveur pour démarrer le jeu simultanément chez tous les clients
 * 
 * Quand un joueur appuie sur START dans le lobby, le serveur attend que tous les joueurs
 * soient prêts, puis envoie ce packet à tous les clients pour lancer le jeu en même temps.
 */
class StartGamePacket : public IPacket {
public:
    uint8_t playerCount;      // Nombre de joueurs dans la partie
    uint32_t gameStartTime;   // Timestamp de démarrage (pour sync ultra-précise si besoin)

    StartGamePacket() : playerCount(0), gameStartTime(0) {}
    
    StartGamePacket(uint8_t count, uint32_t startTime = 0) 
        : playerCount(count), gameStartTime(startTime) {}

    PacketType getType() const override {
        return PacketType::START_GAME;
    }

    std::vector<uint8_t> serialize() const override {
        std::vector<uint8_t> data;
        data.reserve(5); // 1 + 4 bytes
        
        data.push_back(playerCount);
        
        // Serialize game start time (big-endian)
        data.push_back((gameStartTime >> 24) & 0xFF);
        data.push_back((gameStartTime >> 16) & 0xFF);
        data.push_back((gameStartTime >> 8) & 0xFF);
        data.push_back(gameStartTime & 0xFF);
        
        return data;
    }

    void deserialize(const std::vector<uint8_t>& data) override {
        if (data.size() < 5) {
            std::cerr << "[StartGamePacket] Invalid data size: " << data.size() << std::endl;
            return;
        }
        
        playerCount = data[0];
        
        // Deserialize game start time (big-endian)
        gameStartTime = (static_cast<uint32_t>(data[1]) << 24) |
                       (static_cast<uint32_t>(data[2]) << 16) |
                       (static_cast<uint32_t>(data[3]) << 8) |
                       static_cast<uint32_t>(data[4]);
    }
};

#endif /* !STARTGAMEPACKET_HPP_ */
