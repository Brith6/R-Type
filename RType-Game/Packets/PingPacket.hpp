#pragma once
#include "IPacket.hpp"
#include <chrono>

class PingPacket : public IPacket {
public:
    uint32_t pingId;
    int64_t timestamp;  // Microseconds since epoch
    
    PingPacket() : pingId(0), timestamp(0) {}
    
    PacketType getType() const override { 
        return PacketType::PING; 
    }
    
    std::vector<uint8_t> serialize() const override {
        std::vector<uint8_t> data;
        data.resize(12);  // 4 bytes pingId + 8 bytes timestamp
        
        // pingId (4 bytes)
        data[0] = (pingId >> 24) & 0xFF;
        data[1] = (pingId >> 16) & 0xFF;
        data[2] = (pingId >> 8) & 0xFF;
        data[3] = pingId & 0xFF;
        
        // timestamp (8 bytes)
        for (int i = 0; i < 8; ++i) {
            data[4 + i] = (timestamp >> (56 - i * 8)) & 0xFF;
        }
        
        return data;
    }
    
    void deserialize(const std::vector<uint8_t>& data) override {
        if (data.size() < 12) return;
        
        pingId = (data[0] << 24) | (data[1] << 16) | 
                 (data[2] << 8) | data[3];
        
        timestamp = 0;
        for (int i = 0; i < 8; ++i) {
            timestamp |= (int64_t)data[4 + i] << (56 - i * 8);
        }
    }
};