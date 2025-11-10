/*
** EPITECH PROJECT, 2025
** G-CPP-500-COT-5-1-rtype-2
** File description:
** ReadyPacket - Signal qu'un joueur est prêt à démarrer
*/

#ifndef READYPACKET_HPP_
#define READYPACKET_HPP_

#include "IPacket.hpp"

/**
 * @brief Packet envoyé par un client pour indiquer qu'il est prêt à démarrer la partie
 * 
 * Quand le joueur appuie sur START dans le lobby, le client envoie ce packet.
 * Le serveur attend que tous les joueurs connectés soient "ready", puis envoie
 * un START_GAME à tous les clients simultanément.
 */
class ReadyPacket : public IPacket {
public:
    uint8_t playerId;   // ID du joueur qui est prêt
    bool isReady;       // true = prêt, false = pas prêt (permet d'annuler)

    ReadyPacket() : playerId(0), isReady(true) {}
    
    ReadyPacket(uint8_t id, bool ready = true) 
        : playerId(id), isReady(ready) {}

    PacketType getType() const override {
        return PacketType::READY;
    }

    std::vector<uint8_t> serialize() const override {
        std::vector<uint8_t> data;
        data.reserve(2);
        data.push_back(playerId);
        data.push_back(isReady ? 1 : 0);
        return data;
    }

    void deserialize(const std::vector<uint8_t>& data) override {
        if (data.size() < 2) {
            std::cerr << "[ReadyPacket] Invalid data size: " << data.size() << std::endl;
            return;
        }
        playerId = data[0];
        isReady = (data[1] != 0);
    }
};

#endif /* !READYPACKET_HPP_ */
