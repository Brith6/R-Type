/*
** EPITECH PROJECT, 2025
** G-CPP-500-COT-5-1-rtype-2
** File description:
** GameStatePacket - État complet du jeu (envoyé par le serveur)
*/

#ifndef GAMESTATEPACKET_HPP_
#define GAMESTATEPACKET_HPP_

#include "IPacket.hpp"
#include <vector>
#include <cstring>

/**
 * @brief Snapshot d'une entité du jeu
 */
struct EntitySnapshot {
    uint32_t entityId;
    uint8_t type;  // 0=Player, 1=Enemy, 2=Projectile, 3=PowerUp
    uint8_t playerId;  // ID du joueur propriétaire (pour type=0, Player)
    float x, y;
    float rotation;
    int health;

    EntitySnapshot()
        : entityId(0), type(0), playerId(255), x(0), y(0), rotation(0), health(0) {}
};

/**
 * @brief Packet contenant l'état complet du jeu
 *
 * Envoyé par le serveur à tous les clients (60 fois/seconde)
 *
 * Format:
 * [4 bytes: frame number]
 * [4 bytes: nombre d'entités]
 * [N * EntitySnapshot: les entités]
 * [4 bytes: score]
 * [1 byte: gameOver flag]
 */
class GameStatePacket : public IPacket {
public:
    uint32_t frame;
    std::vector<EntitySnapshot> entities;
    int score;
    bool gameOver;

    GameStatePacket() : frame(0), score(0), gameOver(false) {}

    PacketType getType() const override {
        return PacketType::GAME_STATE;
    }
    std::vector<uint8_t> serialize() const override;
    void deserialize(const std::vector<uint8_t> &data) override;
};

#endif /* !GAMESTATEPACKET_HPP_ */
