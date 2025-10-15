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
    private:
        std::size_t _idx;
        std::size_t _lastIdx;
        std::vector<std::size_t> _free_idx;
        std::vector<std::unique_ptr<Room>> _rooms;

};

#endif /* !ROOMMANAGER_HPP_ */
