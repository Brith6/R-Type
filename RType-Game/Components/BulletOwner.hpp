#pragma once

#include <cstdint>

/**
 * @brief Component to track which player owns a bullet
 * This prevents friendly fire between players
 */
struct BulletOwner {
    uint8_t player_id;  // Which player shot this bullet
    
    BulletOwner() : player_id(255) {}  // 255 = enemy bullet
    explicit BulletOwner(uint8_t id) : player_id(id) {}
};
