#include "LobbyPacket.hpp"
#include <cstring>
#include <iostream>

LobbyPacket::LobbyPacket() 
    : action(LobbyAction::LIST_ROOMS), roomId(0), roomPort(0) {}

LobbyPacket::LobbyPacket(LobbyAction act) 
    : action(act), roomId(0), roomPort(0) {}

PacketType LobbyPacket::getType() const {
    return PacketType::LOBBY;
}

std::vector<uint8_t> LobbyPacket::serialize() const {
    std::vector<uint8_t> data;
    data.push_back(static_cast<uint8_t>(action));
    
    switch (action) {
        case LobbyAction::LIST_ROOMS:
            break;
            
        case LobbyAction::ROOM_LIST: {
            uint16_t roomCount = static_cast<uint16_t>(rooms.size());
            data.push_back((roomCount >> 8) & 0xFF);
            data.push_back(roomCount & 0xFF);
            
            for (const auto& room : rooms) {
                // Room ID (4 bytes)
                data.push_back((room.roomId >> 24) & 0xFF);
                data.push_back((room.roomId >> 16) & 0xFF);
                data.push_back((room.roomId >> 8) & 0xFF);
                data.push_back(room.roomId & 0xFF);
                
                // Room name
                uint8_t nameLen = static_cast<uint8_t>(room.roomName.length());
                data.push_back(nameLen);
                for (char c : room.roomName) {
                    data.push_back(static_cast<uint8_t>(c));
                }
                
                // Port (2 bytes)
                data.push_back((room.port >> 8) & 0xFF);
                data.push_back(room.port & 0xFF);
                
                // Players
                data.push_back(room.currentPlayers);
                data.push_back(room.maxPlayers);
                
                // In game
                data.push_back(room.inGame ? 1 : 0);
            }
            break;
        }
        
        case LobbyAction::CREATE_ROOM: {
            uint8_t nameLen = static_cast<uint8_t>(roomName.length());
            data.push_back(nameLen);
            for (char c : roomName) {
                data.push_back(static_cast<uint8_t>(c));
            }
            break;
        }
        
        case LobbyAction::JOIN_ROOM: {
            data.push_back((roomId >> 24) & 0xFF);
            data.push_back((roomId >> 16) & 0xFF);
            data.push_back((roomId >> 8) & 0xFF);
            data.push_back(roomId & 0xFF);
            break;
        }
        
        case LobbyAction::ROOM_CREATED:
        case LobbyAction::ROOM_JOINED: {
            data.push_back((roomId >> 24) & 0xFF);
            data.push_back((roomId >> 16) & 0xFF);
            data.push_back((roomId >> 8) & 0xFF);
            data.push_back(roomId & 0xFF);
            
            data.push_back((roomPort >> 8) & 0xFF);
            data.push_back(roomPort & 0xFF);
            break;
        }
        
        case LobbyAction::ERROR: {
            uint8_t msgLen = static_cast<uint8_t>(errorMessage.length());
            data.push_back(msgLen);
            for (char c : errorMessage) {
                data.push_back(static_cast<uint8_t>(c));
            }
            break;
        }
    }
    
    return data;
}

void LobbyPacket::deserialize(const std::vector<uint8_t> &data) {
    if (data.empty()) return;
    
    size_t offset = 0;
    action = static_cast<LobbyAction>(data[offset++]);
    
    switch (action) {
        case LobbyAction::LIST_ROOMS:
            break;
            
        case LobbyAction::ROOM_LIST: {
            if (offset + 2 > data.size()) return;
            
            uint16_t roomCount = (data[offset] << 8) | data[offset + 1];
            offset += 2;
            
            rooms.clear();
            for (uint16_t i = 0; i < roomCount; i++) {
                if (offset + 4 > data.size()) break;
                
                RoomInfo room;
                room.roomId = (data[offset] << 24) | (data[offset + 1] << 16) 
                            | (data[offset + 2] << 8) | data[offset + 3];
                offset += 4;
                
                if (offset >= data.size()) break;
                uint8_t nameLen = data[offset++];
                if (offset + nameLen > data.size()) break;
                room.roomName = std::string(data.begin() + offset, 
                                           data.begin() + offset + nameLen);
                offset += nameLen;
                
                if (offset + 2 > data.size()) break;
                room.port = (data[offset] << 8) | data[offset + 1];
                offset += 2;
                
                if (offset + 2 > data.size()) break;
                room.currentPlayers = data[offset++];
                room.maxPlayers = data[offset++];
                
                if (offset >= data.size()) break;
                room.inGame = (data[offset++] != 0);
                
                rooms.push_back(room);
            }
            break;
        }
        
        case LobbyAction::CREATE_ROOM: {
            if (offset >= data.size()) return;
            uint8_t nameLen = data[offset++];
            if (offset + nameLen > data.size()) return;
            roomName = std::string(data.begin() + offset, 
                                  data.begin() + offset + nameLen);
            break;
        }
        
        case LobbyAction::JOIN_ROOM: {
            if (offset + 4 > data.size()) return;
            roomId = (data[offset] << 24) | (data[offset + 1] << 16) 
                   | (data[offset + 2] << 8) | data[offset + 3];
            break;
        }
        
        case LobbyAction::ROOM_CREATED:
        case LobbyAction::ROOM_JOINED: {
            if (offset + 6 > data.size()) return;
            roomId = (data[offset] << 24) | (data[offset + 1] << 16) 
                   | (data[offset + 2] << 8) | data[offset + 3];
            offset += 4;
            roomPort = (data[offset] << 8) | data[offset + 1];
            break;
        }
        
        case LobbyAction::ERROR: {
            if (offset >= data.size()) return;
            uint8_t msgLen = data[offset++];
            if (offset + msgLen > data.size()) return;
            errorMessage = std::string(data.begin() + offset, 
                                      data.begin() + offset + msgLen);
            break;
        }
    }
}

// Helper methods
LobbyPacket LobbyPacket::createListRequest() {
    return LobbyPacket(LobbyAction::LIST_ROOMS);
}

LobbyPacket LobbyPacket::createCreateRoomRequest(const std::string& name) {
    LobbyPacket packet(LobbyAction::CREATE_ROOM);
    packet.roomName = name;
    return packet;
}

LobbyPacket LobbyPacket::createJoinRoomRequest(uint32_t roomId) {
    LobbyPacket packet(LobbyAction::JOIN_ROOM);
    packet.roomId = roomId;
    return packet;
}

LobbyPacket LobbyPacket::createRoomListResponse(const std::vector<RoomInfo>& rooms) {
    LobbyPacket packet(LobbyAction::ROOM_LIST);
    packet.rooms = rooms;
    return packet;
}

LobbyPacket LobbyPacket::createRoomCreatedResponse(uint32_t roomId, uint16_t port) {
    LobbyPacket packet(LobbyAction::ROOM_CREATED);
    packet.roomId = roomId;
    packet.roomPort = port;
    return packet;
}

LobbyPacket LobbyPacket::createRoomJoinedResponse(uint32_t roomId, uint16_t port) {
    LobbyPacket packet(LobbyAction::ROOM_JOINED);
    packet.roomId = roomId;
    packet.roomPort = port;
    return packet;
}

LobbyPacket LobbyPacket::createErrorResponse(const std::string& error) {
    LobbyPacket packet(LobbyAction::ERROR);
    packet.errorMessage = error;
    return packet;
}