/*
** EPITECH PROJECT, 2025
** Rebirth [WSL: Ubuntu]
** File description:
** server
*/

#include <iostream>
#include "ServerHub.hpp"
#include "../LoginPackets.hpp"
#include "../RoomPackets.hpp"


ServerHub::ServerHub(boost::asio::io_context &io, short port) :
    _io(io),
    _acceptor(io, boost::asio::ip::tcp::endpoint(boost::asio::ip::tcp::v4(), port))
{
    _idx =  0;
    boost::asio::ip::tcp::endpoint local_endpoint = _acceptor.local_endpoint();
    // boost::asio::ip::tcp::socket socket(_io);
    // _acceptor.accept(socket);
    // std::cout << "[SERVER HUB]: Creation (Port = " << local_endpoint.port() << ") connection with \"" << _acceptor.remote_endpoint() <<  "\"." << std::endl;
    std::cout << "[SERVER HUB]: Creation (Port = " << local_endpoint.port() << ")." << std::endl;
    return;
}

ServerHub::~ServerHub()
{
    std::cout << "[SERVER HUB]: Destruction." << std::endl;
}

void ServerHub::start()
{
    _s.set_SIGINIT_action();
    this->startAccept();
}

void ServerHub::stop()
{
}

void ServerHub::run()
{
}

void ServerHub::startAccept()
{
    std::cout << "[SERVER HUB]: Start accept." << std::endl;
    auto socket = std::make_shared<boost::asio::ip::tcp::socket>(_io);
    _acceptor.async_accept(
        *socket,
        [this, socket](const boost::system::error_code &errc)
        {
            if (!errc) {
                this->handleAccept(socket);
            } else {
                std::cerr << "[SERVER]: Error: " << errc.message() << std::endl;
            }
            startAccept();
        }
    );
    return;
}

void ServerHub::handleAccept(std::shared_ptr<boost::asio::ip::tcp::socket> socket)
{
    std::cout << "[SERVER HUB]: New connection accepted." << std::endl;
    socket->async_read_some(
        boost::asio::buffer(_buffer),
        [this, socket, _buffer = std::move(_buffer)](const boost::system::error_code &errc, std::size_t bytes_transferred)
        {
            if (!errc) {
                this->handleRead(socket);
            } else if (errc == boost::asio::error::eof) {
                std::cerr << "[SERVER HUB]: Client disconnected." << std::endl;
            } else {
                std::cerr << "[SERVER HUB]: Error: " << errc.message() << std::endl;
            }
        }
    );
    return;
}

void ServerHub::handleWrite(std::shared_ptr<boost::asio::ip::tcp::socket> socket, std::vector<uint8_t> buffer, std::size_t bytes_transferred)
{
    auto response_buffer = std::make_shared<std::vector<uint8_t>>(std::move(buffer));

    boost::asio::async_write(*socket, boost::asio::buffer(*response_buffer),
        [this, socket, response_buffer](const boost::system::error_code &errc, std::size_t) {
            if (!errc) {
                std::cout << "[SERVER HUB]: Message sended." << std::endl;
                handleAccept(socket);
            } else {
                std::cerr << "[SERVER HUB]: Error: " << errc.message() << std::endl;
            }
        });
}

void ServerHub::handleRead(std::shared_ptr<boost::asio::ip::tcp::socket> socket)
{
    std::cout << "[SERVER HUB]: Read connection." << std::endl;
    auto buffer = std::make_shared<std::vector<uint8_t>>(1024);

    socket->async_read_some(
        boost::asio::buffer(*buffer),
        [this, socket, buffer](const boost::system::error_code &errc, std::size_t bytes_transferred)
        {
            if (!errc) {
                std::cout << "[SERVER HUB]: Message received (" << bytes_transferred << " bytes)" << std::endl;
                auto packets = _p.parsePacket(*buffer);
                if (!packets) {
                    std::cerr << "[SERVER HUB]: Invalid or incomplete packet." << std::endl;
                    return;
                }
                if (packets && packets->getType() == PacketType::LOGIN) {
                    auto login = dynamic_cast<LoginPacket *>(packets.get());
                    std::cout << "[SERVER HUB]: login -> User: " << login->username << " Password: " << login->password << " Game: " << login->game << "."<< std::endl;
                    _list_client.push_back({.name = login->username, .password = login->password, .game = login->game});

                    // Try to reuse an existing non-full room for this game
                    std::optional<RoomSlot*> chosen;
                    for (auto &room : _rooms) {
                        if (room.game == login->game && room.assigned < MAX_ROOM_PLAYERS) {
                            chosen = &room;
                            break;
                        }
                    }

                    unsigned short targetPort = 0;
                    if (chosen.has_value()) {
                        // Reuse existing room
                        RoomSlot* slotPtr = chosen.value();
                        slotPtr->assigned += 1;
                        targetPort = slotPtr->port;
                        std::cout << "[SERVER HUB]: Reusing room idx=" << slotPtr->roomIdx
                                  << " on port=" << targetPort << " (" << slotPtr->assigned
                                  << "/" << MAX_ROOM_PLAYERS << ")" << std::endl;
                    } else {
                        // Create a new room
                        InitRoom data = {.worker_threads = 4, .file_process = ".Room[" + std::to_string(_idx++) + std::string("].proc"),  .port = 0, .game = login->game};
                        _r.AddRoom(data);
                        DataRoom d;
                        std::ifstream file(data.file_process, std::ios::binary);

                        std::cout << "=== [SERVER ROOM]: Track parent. ===" << std::endl;
                        if (file.is_open()) {
                            file.read(reinterpret_cast<char *>(&d), sizeof(d));
                            std::cout << "[SERVER ROOM][" << d.idx << "] : port = " << d.port << std::endl;
                            file.close();
                        }
                        targetPort = d.port;
                        // Track occupancy locally
                        RoomSlot slot{.roomIdx = _r.getLastRoom()->getIdx(), .port = targetPort, .assigned = 1, .game = login->game};
                        _rooms.push_back(slot);
                        std::cout << "[SERVER HUB]: Created room idx=" << slot.roomIdx << " on port=" << slot.port << std::endl;
                    }

                    RoomPacket *rp = new RoomPacket(targetPort);
                    std::vector<uint8_t> packetData  = _p.buildPacket(*rp);
                    this->handleWrite(socket, packetData , bytes_transferred);
                }
            } else if (errc == boost::asio::error::eof) {
                std::cout << "[SERVER HUB]: Client disconnected properly." << std::endl;
            } else if (errc == boost::asio::error::connection_reset) {
                std::cerr << "[SERVER HUB]: Connection reset by customer." << std::endl;
            } else {
                std::cerr << "[SERVER HUB]: Error : " << errc.message() << std::endl;
            }
        }
    );
}


void ServerHub::Rx()
{
}

void ServerHub::Tx()
{
}
