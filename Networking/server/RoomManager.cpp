/*
** EPITECH PROJECT, 2025
** Rebirth [WSL: Ubuntu]
** File description:
** RoomManager
*/

#include "RoomManager.hpp"
#include "../../RType-Game/Packets/LobbyPacket.hpp"

RoomMangager::RoomMangager()
{
    _idx = 0;
}

RoomMangager::~RoomMangager()
{
    // this->RemoveAllRoom();
    // for (auto &room : _rooms) {
    //     if (room.has_value()) {
    //         room->stop();      // kill(SIGINT)
    //         room.reset();      // appelle le destructeur Room
    //     }
    // }
    for (int x{0}; x < _idx; x++)
        wait(NULL);
}

std::size_t RoomMangager::SpawnRoom()
{
    if (!_free_idx.empty()) {
        std::size_t idx = _free_idx.back();
        _free_idx.pop_back();
        return idx;
    }
    return _idx++;
}

void RoomMangager::AddRoom(InitRoom data)
{
    _lastIdx = this->SpawnRoom();
    data.idx = _lastIdx;
    if (_rooms.size() <= _lastIdx)
        _rooms.resize(_lastIdx + 1);
    _rooms[_lastIdx] = std::make_unique<Room>(data);
    _rooms[_lastIdx]->start();
    usleep(2000);
    return;
}

void RoomMangager::RemoveAllRoom()
{
    for (auto &room : _rooms)
        this->RemoveSpecificRoom(room->getIdx());
    return;
}

void RoomMangager::RemoveSpecificRoom(std::size_t idx)
{
    if (_rooms.size() > idx) {
        _idx--;
        _free_idx.push_back(_rooms[idx]->getIdx());
        _rooms[idx]->stop();
        _rooms[idx].reset();
    }
    return;
}

std::size_t RoomMangager::size() const
{
    return _idx;
}

const std::unique_ptr<Room> &RoomMangager::getLastRoom() const
{
    return _rooms[_lastIdx];
}

std::vector<RoomInfo> RoomMangager::getRoomList() const {
    std::vector<RoomInfo> rooms;
    
    for (size_t i = 0; i < _rooms.size(); i++) {
        const auto& room = _rooms[i];
        if (!room) continue;
        
        RoomInfo info;
        info.roomId = i + 1000;
        info.roomName = "Room " + std::to_string(info.roomId);
        info.port = room->getPort();
        info.currentPlayers = 0;  // TODO: Track this
        info.maxPlayers = 4;
        info.inGame = false;  // TODO: Track this
        
        rooms.push_back(info);
    }
    
    return rooms;
}

Room* RoomMangager::findRoomById(uint32_t roomId) {
    size_t index = roomId - 1000;
    
    if (index >= _rooms.size() || !_rooms[index]) {
        return nullptr;
    }
    
    return _rooms[index].get();
}

uint32_t RoomMangager::generateRoomId() {
    return _next_room_id++;
}