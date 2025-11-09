/*
** EPITECH PROJECT, 2025
** Rebirth [WSL: Ubuntu]
** File description:
** RoomManager
*/

#ifndef ROOMMANAGER_HPP_
#define ROOMMANAGER_HPP_
#include <iostream>
#include <fstream>
#include <sys/types.h>
#include <sys/wait.h>
#include <signal.h>
#include <vector>
#include <optional>
#include "../Signal.hpp"
#include "Room.hpp"
#include "../../RType-Game/Packets/LobbyPacket.hpp"

class RoomMangager {
    public:
        RoomMangager();
        ~RoomMangager();
        std::size_t SpawnRoom();
        void AddRoom(InitRoom data);
        void RemoveAllRoom();
        void RemoveSpecificRoom(std::size_t idx);
        std::size_t size() const;
        const std::unique_ptr<Room> &getLastRoom() const;
        std::vector<RoomInfo> getRoomList() const;
        Room* findRoomById(uint32_t roomId);
        uint32_t generateRoomId();
    private:
        std::size_t _idx;
        std::size_t _lastIdx;
        std::vector<std::size_t> _free_idx;
        std::vector<std::unique_ptr<Room>> _rooms;
        uint32_t _next_room_id = 1000;

};

#endif /* !ROOMMANAGER_HPP_ */
