/*
** EPITECH PROJECT, 2025
** Rebirth [WSL: Ubuntu]
** File description:
** Room
*/

#include "Room.hpp"
#include <atomic>
#include <condition_variable>

Room::Room(InitRoom data)
{
    // bon je vais faire une structure data room pour pouvoir mmettre toutes les informations en relation a la creation de la room a l'interieur.
    // je dois le faire le plus tot possible c'est mieux pour moi.
    _idx = data.idx;
    _worker_theads = data.worker_threads;
    _port = data.port;
    _file_process = data.file_process;
    return;
}

Room::~Room()
{
    // std::remove(_file_process.c_str());
    if (this->getPid() > 0) {
        std::cout << " ----> [ROOM][" << this->getIdx() << "]: Destruction (pid = " << this->getPid() << ")." << std::endl;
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

unsigned short Room::getPort() const
{
    return _port;
}

void Room::start()
{
    this->setPid();
    if (this->getPid() < 0) {
        std::cout << " ----> [ROOM][" << this->getIdx() << "]: Fail of Creation (pid = " << this->getPid() << ")." << std::endl;
        return;
    }
    if (!this->getPid()) {
        this->run();
        std::exit(0);
    }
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
    std::cout << "[ROOM][" << this->getIdx() << "]: Creation (pid = " << this->getPid() << ")." << std::endl;
    
    boost::asio::io_context io;
    auto server = std::make_shared<ServerRoom>(this->getIdx(), io, this->getPort(), _worker_theads);
    
    // Get the actual port assigned to the UDP socket BEFORE starting threads
    _port = server->getPort();
    std::cout << " ----> [ROOM][" << this->getIdx() << "]: UDP socket bound to port " << _port << std::endl;
    
    // Create a barrier to synchronize async operations startup
    std::condition_variable cv;
    std::mutex sync_mutex;
    bool async_ops_ready = false;
    
    std::thread io_thread(
        [this, &io, server, &cv, &sync_mutex, &async_ops_ready] ()
        {
            std::cout << " ----> [ROOM][" << this->getIdx() << "]: Game in progress." << std::endl;
            
            // Launch async operations INSIDE the io_context thread
            server->start();  // Start receiving packets (calls Rx() which uses shared_from_this())
            
            // NOTE: Tx() is now called directly in ServerRoom::run() loop, so we don't need start_tx_loop anymore
            // start_tx_loop(server, io);  // REMOVED: duplicate Tx() calls cause empty packets when game is paused
            
            // Signal that async operations are launched
            {
                std::lock_guard<std::mutex> lock(sync_mutex);
                async_ops_ready = true;
            }
            cv.notify_one();
            
            // Now run the io_context (blocks here until io.stop() is called)
            io.run();
            std::cout << " ----> [ROOM][" << this->getIdx() << "]: io_context stopped." << std::endl;
        }
    );
    
    // Wait for async operations to be launched
    {
        std::unique_lock<std::mutex> lock(sync_mutex);
        cv.wait(lock, [&async_ops_ready] { return async_ops_ready; });
    }
    std::cout << " ----> [ROOM][" << this->getIdx() << "]: Async operations started." << std::endl;
    
    _s.set_SIGINIT_action();
    DataRoom d = {.idx = _idx, .port = this->getPort()};
    std::ofstream file(_file_process, std::ios::binary);

    if (file.is_open()) {
        file.write(reinterpret_cast<char *>(&d), sizeof(d));
        file.close();
    } else {
        std::cerr << "----> [ROOM][" << this->getIdx() << "] : Error." << std::endl;
    }
    while (!lp) {
        usleep(100000);
    }
    std::cout << " ----> [ROOM][" << this->getIdx() << "]: Game is stopped." << std::endl;       
    io.stop();
    if (io_thread.joinable()) {
        io_thread.join();
    }
    std::remove(_file_process.c_str());
}

void Room::stop()
{
    //je dois me servir des features du language C++ pour gerer le timer.
    usleep(5000);
    kill(this->getPid(), SIGINT);
    std::cout << " ----> [ROOM][" << this->getIdx() << "]: Forced Destruction (pid = " << this->getPid() << ")." << std::endl;
    wait(NULL);
    return;
}
