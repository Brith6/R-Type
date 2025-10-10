/*
** EPITECH PROJECT, 2025
** Rebirth [WSL: Ubuntu]
** File description:
** Room
*/

#ifndef ROOM_HPP_
#define ROOM_HPP_
#include <iostream>
#include <sys/types.h>
#include <sys/wait.h>
#include <signal.h>
#include <vector>
#include <optional>
#include "Signal.hpp"
#include "ServerRoom.hpp"

struct DataRoom {
    std::size_t idx;
    std::size_t worker_threads;
};

class Room {
    public:
        Room(DataRoom data);
        ~Room();
        std::size_t getIdx() const;
        void setPid();
        pid_t getPid() const;
        void run();
        void stop();
    protected:
    private:
        SIGNAL::SIGNAL_LOOP _s;
        std::size_t _worker_theads;
        std::size_t _idx;
        pid_t _pid;
};

class RoomMangager {
    public:
        RoomMangager();
        ~RoomMangager();
        std::size_t SpawnRoom();
        void AddRoom(std::size_t worker_threads);
        void RemoveAllRoom();
        void RemoveSpecificRoom(std::size_t idx);
        std::size_t size() const;
    private:
        std::size_t _idx;
        std::vector<std::size_t> _free_idx;
        std::vector<std::optional<Room>> _rooms;
};

#endif /* !ROOM_HPP_ */
