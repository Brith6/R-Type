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
        
        boost::asio::io_context io;
        auto server = std::make_shared<ServerRoom>(this->getIdx(), io, 0, _worker_theads);

        std::thread io_thread(
            [this, &io] ()
            {
                std::cout << " ----> [ROOM]["<< this->getIdx() <<"]: Game in progress." << std::endl;
                io.run();
                std::cout << " ----> [ROOM]["<< this->getIdx() <<"]: io_context stopped." << std::endl;
                return;
            }
        );
        server->Rx();
        start_tx_loop(server, io);
        _s.set_SIGINIT_action();
        while (!lp) {
            usleep(100000);
        }
        std::cout << " ----> [ROOM]["<< this->getIdx() <<"]: Game is stopped." << std::endl;       
        io.stop();
        if (io_thread.joinable()) {
            io_thread.join();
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
