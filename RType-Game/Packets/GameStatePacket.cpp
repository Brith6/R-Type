/*
** EPITECH PROJECT, 2025
** G-CPP-500-COT-5-1-rtype-2
** File description:
** GameStatePacket - État complet du jeu (envoyé par le serveur)
*/

#include "GameStatePacket.hpp"

std::vector<uint8_t> GameStatePacket::serialize() const {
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

void GameStatePacket::deserialize(const std::vector<uint8_t> &data) {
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