/*
** EPITECH PROJECT, 2025
** G-CPP-500-COT-5-1-rtype-2
** File description:
** SpawnPacket - Notifie le spawn d'une entité
*/

#ifndef SPAWNPACKET_HPP_
#define SPAWNPACKET_HPP_

#include "IPacket.hpp"
#include <cstring>
#include <iostream>

/**
 * @brief Types d'entités pouvant être spawn
 */
enum class EntityType : uint8_t {
    PLAYER = 0x01,
    ENEMY = 0x02,
    BULLET = 0x03,
    POWERUP = 0x04,
    OBSTACLE = 0x05
};

/**
 * @brief Packet notifiant le spawn d'une nouvelle entité
 * 
 * Envoyé par le serveur à tous les clients quand une nouvelle
 * entité apparaît dans le jeu (joueur qui rejoint, ennemi spawn, etc.)
 */
class SpawnPacket : public IPacket {
public:
    uint32_t entityID;      // ID unique de l'entité
    EntityType entityType;  // Type d'entité
    float posX;             // Position X initiale
    float posY;             // Position Y initiale
    uint8_t ownerPlayerID;  // ID du joueur propriétaire (0 si aucun)

    SpawnPacket();
    SpawnPacket(uint32_t id, EntityType type, float x, float y, uint8_t owner = 0);

    PacketType getType() const override {
        return PacketType::SPAWN_ENTITY;
    }

    std::vector<uint8_t> serialize() const override;
    void deserialize(const std::vector<uint8_t>& data) override;
};

#endif /* !SPAWNPACKET_HPP_ */
