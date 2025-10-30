/*
** EPITECH PROJECT, 2025
** G-CPP-500-COT-5-1-rtype-2
** File description:
** DestroyPacket - Notifie la destruction d'une entité
*/

#ifndef DESTROYPACKET_HPP_
#define DESTROYPACKET_HPP_

#include "IPacket.hpp"
#include <cstring>
#include <iostream>

/**
 * @brief Raisons possibles de destruction d'une entité
 */
enum class DestroyReason : uint8_t {
    KILLED = 0x01,          // Tué par une autre entité
    OUT_OF_BOUNDS = 0x02,   // Sorti de la zone de jeu
    TIMEOUT = 0x03,         // Durée de vie expirée
    PLAYER_LEFT = 0x04      // Le joueur a quitté
};

/**
 * @brief Packet notifiant la destruction d'une entité
 * 
 * Envoyé par le serveur à tous les clients quand une entité
 * est détruite (mort, sortie de zone, etc.)
 */
class DestroyPacket : public IPacket {
public:
    uint32_t entityID;          // ID de l'entité détruite
    DestroyReason reason;       // Raison de la destruction
    uint32_t killerEntityID;    // ID de l'entité qui a tué (0 si aucun)

    DestroyPacket();
    DestroyPacket(uint32_t id, DestroyReason r, uint32_t killer = 0);

    PacketType getType() const override {
        return PacketType::DESTROY_ENTITY;
    }

    std::vector<uint8_t> serialize() const override;
    void deserialize(const std::vector<uint8_t>& data) override;
};

#endif /* !DESTROYPACKET_HPP_ */
