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
#include "../../RType-Game/Packets/LobbyPacket.hpp"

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
                // Continue reading on the same socket
                socket->async_read_some(
                    boost::asio::buffer(_buffer),
                    [this, socket](const boost::system::error_code &errc2, std::size_t) {
                        if (!errc2) {
                            this->handleRead(socket);
                        } else if (errc2 == boost::asio::error::eof) {
                            std::cerr << "[SERVER HUB]: Client disconnected." << std::endl;
                        } else {
                            std::cerr << "[SERVER HUB]: Error: " << errc2.message() << std::endl;
                        }
                    }
                );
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
                } else if (packets && packets->getType() == PacketType::LOBBY) {
                    auto* lobbyPacket = dynamic_cast<LobbyPacket*>(packets.get());
                    if (lobbyPacket) {
                        handleLobbyPacket(socket, lobbyPacket);
                    }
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

void ServerHub::handleLobbyPacket(std::shared_ptr<boost::asio::ip::tcp::socket> socket,
                                  LobbyPacket* packet) {
    std::vector<uint8_t> responseData;
    
    switch (packet->action) {
        case LobbyAction::LIST_ROOMS: {
            std::cout << "[ServerHub] Client requests room list" << std::endl;
            
            // Build room list from _rooms (RoomSlot) which has the correct ports
            std::vector<RoomInfo> rooms;
            for (const auto& slot : _rooms) {
                RoomInfo info;
                info.roomId = slot.roomIdx + 1000;  // Same ID mapping as RoomManager
                info.roomName = "Room " + std::to_string(info.roomId);
                info.port = slot.port;  // Correct port from RoomSlot
                info.currentPlayers = slot.assigned;  // Number of assigned players
                info.maxPlayers = MAX_ROOM_PLAYERS;
                info.inGame = true;  // Assume rooms are in game by default
                rooms.push_back(info);
            }
            
            auto response = LobbyPacket::createRoomListResponse(rooms);
            responseData = _p.buildPacket(response);
            break;
        }
        
        case LobbyAction::CREATE_ROOM: {
            std::cout << "[ServerHub] Creating room: " << packet->roomName << std::endl;
            
            uint32_t roomId = _r.generateRoomId();
            uint16_t roomPort = 4242 + roomId;
            
            InitRoom initData;
            initData.idx = roomId;
            initData.worker_threads = 4;
            initData.file_process = "./r-type_server";
            initData.port = roomPort;
            initData.game = "rtype";
            
            _r.AddRoom(initData);
            
            auto response = LobbyPacket::createRoomCreatedResponse(roomId, roomPort);
            responseData = _p.buildPacket(response);
            break;
        }
        
        case LobbyAction::JOIN_ROOM: {
            std::cout << "[ServerHub] Client joins room: " << packet->roomId << std::endl;
            
            // Find room in _rooms (RoomSlots) which has correct port
            RoomSlot* foundSlot = nullptr;
            for (auto& slot : _rooms) {
                if (slot.roomIdx + 1000 == packet->roomId) {
                    foundSlot = &slot;
                    break;
                }
            }
            
            if (!foundSlot) {
                auto error = LobbyPacket::createErrorResponse("Room not found!");
                responseData = _p.buildPacket(error);
                break;
            }
            
            auto response = LobbyPacket::createRoomJoinedResponse(
                packet->roomId, foundSlot->port
            );
            responseData = _p.buildPacket(response);
            break;
        }
        
        default:
            std::cerr << "[ServerHub] Unknown lobby action" << std::endl;
            return; // Don't send anything for unknown actions
    }
    
    // Send response and continue reading
    if (!responseData.empty()) {
        handleWrite(socket, responseData, 0);
    }
}

void ServerHub::Rx()
{
}

void ServerHub::Tx()
{
}
