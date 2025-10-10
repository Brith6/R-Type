/*
** EPITECH PROJECT, 2025
** Rebirth [WSL: Ubuntu]
** File description:
** Room
*/

#include "Room.hpp"

Room::Room(DataRoom data)
{
    // bon je vais faire une structure data room pour pouvoir mmettre toutes les informations en relation a la creation de la room a l'interieur.
    // je dois le faire le plus tot possible c'est mieux pour moi.
    _idx = data.idx;
    _worker_theads = data.worker_threads;
    this->setPid();
    if (this->getPid() < 0) {
        std::cout << " ----> [ROOM]["<< this->getIdx() <<"]: Fail of Creation (pid = " << this->getPid() << ")." << std::endl;
        return;
    }
    this->run();
    return;
}

Room::~Room()
{
    if (this->getPid() > 0) {
        std::cout << " ----> [ROOM]["<< this->getIdx() <<"]: Destruction (pid = " << this->getPid() << ")." << std::endl;
    }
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

void start_tx_loop(std::shared_ptr<ServerRoom> server, boost::asio::io_context &io)
{
    auto timer = std::make_shared<boost::asio::steady_timer>(io, std::chrono::milliseconds(16));

    timer->async_wait(
        [server, &io, timer](const boost::system::error_code &errc)
        {
            if (errc) {
                std::cout << "[SERVER]: Error: " << errc.message() << std::endl;
                return;
            }
            server->Tx();
            timer->expires_after(std::chrono::microseconds(16));
            start_tx_loop(server, io);
        }
    );
    return;
}

void Room::run()
{
    if (!this->getPid()) {
        std::cout << " ----> [ROOM]["<< this->getIdx() <<"]: Creation (pid = " << this->getPid() << ")." << std::endl;
        {
            boost::asio::io_context io;
            auto server = std::make_shared<ServerRoom>(this->getIdx(), io, 0, _worker_theads);

            std::thread io_thread(
                [&io] ()
                {
                    io.run();
                    return;
                }
            );
            //genre mes gars peuvent faire une methode d'urgence pour pouvoir arreter la logic de jeu.
            io_thread.detach();
            server->Rx();
            start_tx_loop(server, io);
            // if (server->)
            // while (true) {
                _s.set_SIGINIT_action();
                std::cout << " ----> [ROOM]["<< this->getIdx() <<"]: Game in progress." << std::endl;
                if (lp) {
                    std::cout << " ----> [ROOM]["<< this->getIdx() <<"]: Game is stopped." << std::endl;
                    // break;
                }
            // }
        }
        std::exit(0);
    }
}

void Room::stop()
{
    //je dois me servir des features du language C++ pour gerer le timer.
    usleep(2000);
    kill(this->getPid(), SIGINT);
    std::cout << " ----> [ROOM]["<< this->getIdx() <<"]: Forced Destruction (pid = " << this->getPid() << ")." << std::endl;
    wait(NULL);
    return;
}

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

void RoomMangager::AddRoom(std::size_t worker_threads = 4)
{
    std::size_t idx = this->SpawnRoom();
    DataRoom data = {idx, worker_threads};
    if (_rooms.size() > idx) {
        _rooms[idx] = Room(data);
        _rooms[idx]->run();
    } else {
        _rooms.push_back(Room(data));
        _rooms.back()->run();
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

int main(int ac, char **av)
{
    std::cout << "[SERVER HUB]: start" << std::endl;
    RoomMangager r;
    for (int x{0}; x < 3; x++)
        r.AddRoom();
    // r.RemoveSpecificRoom(0);
    // r.RemoveAllRoom();
    // for (int x{0}; x < 1; x++)
    //     r.AddRoom();
    // r.RemoveAllRoom();
    std::cout << "[SERVER HUB]: end" << std::endl;
    // usleep(2000);
    return 0;
}
