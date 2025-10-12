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
    float x, y;
    float rotation;
    int health;
    
    EntitySnapshot() 
        : entityId(0), type(0), x(0), y(0), rotation(0), health(0) {}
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
    
    std::vector<uint8_t> serialize() const override {
        size_t entitiesSize = entities.size() * sizeof(EntitySnapshot);
        size_t totalSize = sizeof(frame) + sizeof(uint32_t) + entitiesSize 
                         + sizeof(score) + sizeof(uint8_t);
        
        std::vector<uint8_t> data(totalSize);
        size_t offset = 0;
        
        // Frame number
        std::memcpy(data.data() + offset, &frame, sizeof(frame));
        offset += sizeof(frame);
        
        // Nombre d'entités
        uint32_t numEntities = entities.size();
        std::memcpy(data.data() + offset, &numEntities, sizeof(numEntities));
        offset += sizeof(numEntities);
        
        // Entités
        if (numEntities > 0) {
            std::memcpy(data.data() + offset, entities.data(), entitiesSize);
            offset += entitiesSize;
        }
        
        // Score
        std::memcpy(data.data() + offset, &score, sizeof(score));
        offset += sizeof(score);
        
        // Game Over flag
        uint8_t gameOverByte = gameOver ? 1 : 0;
        data[offset] = gameOverByte;
        
        return data;
    }
    
    void deserialize(const std::vector<uint8_t> &data) override {
        size_t offset = 0;
        
        // Frame
        std::memcpy(&frame, data.data() + offset, sizeof(frame));
        offset += sizeof(frame);
        
        // Nombre d'entités
        uint32_t numEntities;
        std::memcpy(&numEntities, data.data() + offset, sizeof(numEntities));
        offset += sizeof(numEntities);
        
        // Entités
        entities.resize(numEntities);
        if (numEntities > 0) {
            size_t entitiesSize = numEntities * sizeof(EntitySnapshot);
            std::memcpy(entities.data(), data.data() + offset, entitiesSize);
            offset += entitiesSize;
        }
        
        // Score
        std::memcpy(&score, data.data() + offset, sizeof(score));
        offset += sizeof(score);
        
        // Game Over
        gameOver = (data[offset] != 0);
    }
};

#endif /* !GAMESTATEPACKET_HPP_ */
