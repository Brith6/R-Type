/*
** EPITECH PROJECT, 2025
** Rebirth [WSL: Ubuntu]
** File description:
** RoomManager
*/

#include "RoomManager.hpp"

RoomMangager::RoomMangager()
{
    _idx = 0;
}

RoomMangager::~RoomMangager()
{
    // this->RemoveAllRoom();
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

void RoomMangager::AddRoom(std::size_t worker_threads)
{
    std::size_t idx = this->SpawnRoom();
    DataRoom data = {idx, worker_threads};
    if (_rooms.size() > idx) {
        _rooms[idx] = Room(data);
    } else {
        _rooms.push_back(Room(data));
    }
    usleep(2000);
    return;
}

void RoomMangager::RemoveAllRoom()
{
    for (auto room : _rooms)
        if (room.has_value())
            this->RemoveSpecificRoom(room->getIdx());
    return;
}

void RoomMangager::RemoveSpecificRoom(std::size_t idx)
{
    if (_rooms.size() > idx) {
        if (_rooms[idx].has_value()) {
            _idx--;
            _free_idx.push_back(_rooms[idx]->getIdx());
            _rooms[idx]->stop();
            _rooms[idx].reset();
        }
    }
    return;
}

std::size_t RoomMangager::size() const
{
    return _idx;
}

