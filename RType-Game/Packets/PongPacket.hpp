#pragma once
#include "IPacket.hpp"

class PongPacket : public IPacket {
public:
    uint32_t pingId;
    int64_t clientTimestamp;
    int64_t serverTimestamp;
    
    PongPacket() : pingId(0), clientTimestamp(0), serverTimestamp(0) {}
    
    PacketType getType() const override { 
        return PacketType::PONG; 
    }
    
    std::vector<uint8_t> serialize() const override {
        std::vector<uint8_t> data;
        data.resize(20);  // 4 + 8 + 8
        
        // pingId
        data[0] = (pingId >> 24) & 0xFF;
        data[1] = (pingId >> 16) & 0xFF;
        data[2] = (pingId >> 8) & 0xFF;
        data[3] = pingId & 0xFF;
        
        // clientTimestamp
        for (int i = 0; i < 8; ++i) {
            data[4 + i] = (clientTimestamp >> (56 - i * 8)) & 0xFF;
        }
        
        // serverTimestamp
        for (int i = 0; i < 8; ++i) {
            data[12 + i] = (serverTimestamp >> (56 - i * 8)) & 0xFF;
        }
        
        return data;
    }
    
    void deserialize(const std::vector<uint8_t>& data) override {
        if (data.size() < 20) return;
        
        pingId = (data[0] << 24) | (data[1] << 16) | 
                 (data[2] << 8) | data[3];
        
        clientTimestamp = 0;
        for (int i = 0; i < 8; ++i) {
            clientTimestamp |= (int64_t)data[4 + i] << (56 - i * 8);
        }
        
        serverTimestamp = 0;
        for (int i = 0; i < 8; ++i) {
            serverTimestamp |= (int64_t)data[12 + i] << (56 - i * 8);
        }
    }
};