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
#include <fstream>
#include "../Signal.hpp"
#include "ServerRoom.hpp"
#include <cstdio>

struct InitRoom {
    std::size_t idx;
    std::size_t worker_threads;
    std::string file_process;
    unsigned short port;
    std::string game;
};

struct DataRoom {
    std::size_t idx;
    unsigned short port;
};

class Room {
    public:
        Room(InitRoom data);
        ~Room();
        Room(const Room&) = delete;
        Room& operator=(const Room &) = delete;
        Room(Room &&) = delete;
        Room& operator=(Room &&) = delete;
        std::size_t getIdx() const;
        void setPid();
        pid_t getPid() const;
        unsigned short getPort() const;
        void start();
        void run();
        void stop();
    protected:
    private:
        SIGNAL::SIGNAL_LOOP _s;
        std::size_t _worker_theads;
        std::size_t _idx;
        pid_t _pid;
        unsigned short _port;
        std::string _file_process;
};

#endif /* !ROOM_HPP_ */
