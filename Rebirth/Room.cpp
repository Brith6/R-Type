/*
** EPITECH PROJECT, 2025
** Rebirth [WSL: Ubuntu]
** File description:
** Room
*/

#include "Room.hpp"

Room::Room(std::size_t idx)
{

    this->setIdx(idx);
    this->setPid();
    if (this->getPid() < 0) {
        std::cout << "[ROOM]["<< this->getIdx() <<"]: Fail of Creation (pid = " << this->getPid() << ")." << std::endl;
        return;
    }
    this->run();
    return;
}

Room::~Room()
{
    if (this->getPid() > 0) {
        std::cout << "[ROOM]["<< this->getIdx() <<"]: Destruction (pid = " << this->getPid() << ")." << std::endl;
    }
    return;
}

void Room::setIdx(std::size_t idx)
{
    _idx = idx;
    return;
}

std::size_t Room::getIdx() const
{
    return _idx;
}

void Room::setPid()
{
    _pid = fork();
    return;
}

pid_t Room::getPid() const
{
    return _pid;
}

void Room::run()
{
    if (!this->getPid()) {
        std::cout << "[ROOM]["<< this->getIdx() <<"]: Creation (pid = " << this->getPid() << ")." << std::endl;
        while (true) {
            _s.set_SIGINIT_action();
            std::cout << "[ROOM]["<< this->getIdx() <<"]: Game in progress." << std::endl;
            if (lp) {
                std::cout << "[ROOM]["<< this->getIdx() <<"]: Game in stoped." << std::endl;
                break;
            }
        }
        std::exit(0);
    }
}

void Room::stop()
{
    //je dois me servir des features du language C++ pour gerer le timer.
    usleep(500);
    kill(this->getPid(), SIGINT);
    std::cout << "[ROOM]["<< this->getIdx() <<"]: Forced Destruction (pid = " << this->getPid() << ")." << std::endl;
    wait(NULL);
    return;
}

RoomMangager::RoomMangager()
{
    _idx = 0;
}

RoomMangager::~RoomMangager()
{
    this->RemoveAllRoom();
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

void RoomMangager::AddRoom()
{
    std::size_t idx = this->SpawnRoom();
    if (_rooms.size() > idx) {
        _rooms[idx] = Room(idx);
        _rooms[idx]->run();
    } else {
        _rooms.push_back(Room(idx));
        _rooms.back()->run();
    }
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

int main(int ac, char **av)
{
    std::cout << "[SERVER HUB]: start" << std::endl;
    RoomMangager r;
    // for (int x{0}; x < 3; x++)
    //     r.AddRoom();
    // r.RemoveSpecificRoom(2);
    // r.RemoveAllRoom();
    // for (int x{0}; x < 1; x++)
    //     r.AddRoom();
    // r.RemoveAllRoom();
    std::cout << "[SERVER HUB]: end" << std::endl;
    return 0;
}
