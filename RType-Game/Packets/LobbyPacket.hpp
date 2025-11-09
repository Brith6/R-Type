#pragma once

#include "IPacket.hpp"
#include <vector>
#include <string>
#include <cstdint>

/**
 * @brief Structure représentant une room disponible
 */
struct RoomInfo {
    uint32_t roomId;
    std::string roomName;
    uint16_t port;
    uint8_t currentPlayers;
    uint8_t maxPlayers;
    bool inGame;
    
    RoomInfo() 
        : roomId(0), roomName(""), port(0), 
          currentPlayers(0), maxPlayers(4), inGame(false) {}
};

/**
 * @brief Type d'action pour le lobby
 */
enum class LobbyAction : uint8_t {
    LIST_ROOMS = 0x01,
    ROOM_LIST = 0x02,
    CREATE_ROOM = 0x03,
    ROOM_CREATED = 0x04,
    JOIN_ROOM = 0x05,
    ROOM_JOINED = 0x06,
    ERROR = 0xFF
};

/**
 * @brief Packet pour communication lobby (TCP)
 */
class LobbyPacket : public IPacket {
public:
    LobbyAction action;
    std::vector<RoomInfo> rooms;
    std::string roomName;
    uint32_t roomId;
    uint16_t roomPort;
    std::string errorMessage;
    
    LobbyPacket();
    LobbyPacket(LobbyAction act);
    ~LobbyPacket() override = default;
    
    PacketType getType() const override;
    std::vector<uint8_t> serialize() const override;
    void deserialize(const std::vector<uint8_t> &data) override;
    
    // Helper methods
    static LobbyPacket createListRequest();
    static LobbyPacket createCreateRoomRequest(const std::string& name);
    static LobbyPacket createJoinRoomRequest(uint32_t roomId);
    static LobbyPacket createRoomListResponse(const std::vector<RoomInfo>& rooms);
    static LobbyPacket createRoomCreatedResponse(uint32_t roomId, uint16_t port);
    static LobbyPacket createRoomJoinedResponse(uint32_t roomId, uint16_t port);
    static LobbyPacket createErrorResponse(const std::string& error);
};