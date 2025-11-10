#include "ClientHub.hpp"
#include "../LoginPackets.hpp"
#include "../RoomPackets.hpp"
#include "../../RType-Game/Packets/LobbyPacket.hpp"
#include <iostream>
#include <chrono>
#include <thread>

ClientHub::ClientHub(boost::asio::io_context& io_context)
    : _io_context(io_context)
    , _socket(io_context)
    , _recv_buffer(1024)
    , _connected(false)
    , _authenticated(false)
    , _last_rtt_ms(0.0f)
    , _avg_rtt_ms(0.0f)
    , _rtt_sample_count(0)
{
}

ClientHub::~ClientHub() {
    disconnect();
}

bool ClientHub::connect(const std::string& host, unsigned short port) {
    std::cout << "[ClientHub] connect() called with host=" << host << " port=" << port << std::endl;
    
    try {
        std::cout << "[ClientHub] Creating endpoint..." << std::endl;
        // Create endpoint directly from IP and port
        boost::asio::ip::tcp::endpoint endpoint(
            boost::asio::ip::address::from_string(host), 
            port
        );
        
        std::cout << "[ClientHub] Endpoint created: " << endpoint << std::endl;
        std::cout << "[ClientHub] Attempting synchronous TCP connect..." << std::endl;
        
        // Simple synchronous connect
        boost::system::error_code ec;
        _socket.connect(endpoint, ec);
        
        if (ec) {
            std::cerr << "[ClientHub] Connection failed: " << ec.message() << std::endl;
            _connected = false;
            return false;
        }
        
        std::cout << "[ClientHub] TCP connect succeeded!" << std::endl;
        _connected = true;
        
        std::cout << "[ClientHub] Connected to " << host << ":" << port << std::endl;
        
        std::cout << "[ClientHub] Starting async read loop..." << std::endl;
        // Start async read loop
        startAsyncRead();
        
        std::cout << "[ClientHub] Connect completed successfully" << std::endl;
        return true;
    } catch (std::exception& e) {
        std::cerr << "[ClientHub] Connection exception: " << e.what() << std::endl;
        _connected = false;
        return false;
    }
}

void ClientHub::disconnect() {
    if (_connected) {
        try {
            _socket.close();
            _connected = false;
            _authenticated = false;
            std::cout << "[ClientHub] Disconnected" << std::endl;
        } catch (std::exception& e) {
            std::cerr << "[ClientHub] Disconnect error: " << e.what() << std::endl;
        }
    }
}

bool ClientHub::isConnected() const {
    return _connected && _socket.is_open();
}

void ClientHub::login(const std::string& username, const std::string& password) {
    if (!isConnected()) {
        if (_error_callback) {
            _error_callback("Not connected to server!");
        }
        return;
    }
    
    LoginPacket packet;
    packet.username = username;
    packet.password = password;
    packet.game = "rtype";
    
    sendPacket(packet);
    std::cout << "[ClientHub] Login request sent for " << username << std::endl;
}

void ClientHub::requestRoomList() {
    if (!isConnected()) {
        if (_error_callback) {
            _error_callback("Not connected!");
        }
        return;
    }
    
    _last_request_time = std::chrono::steady_clock::now();
    auto packet = LobbyPacket::createListRequest();
    sendPacket(packet);
    std::cout << "[ClientHub] Room list requested" << std::endl;
}

void ClientHub::createRoom(const std::string& roomName) {
    if (!isConnected()) {
        if (_error_callback) {
            _error_callback("Not connected!");
        }
        return;
    }
    
    _last_request_time = std::chrono::steady_clock::now();
    auto packet = LobbyPacket::createCreateRoomRequest(roomName);
    sendPacket(packet);
    std::cout << "[ClientHub] Room creation requested: " << roomName << std::endl;
}

void ClientHub::joinRoom(uint32_t roomId) {
    if (!isConnected()) {
        if (_error_callback) {
            _error_callback("Not connected!");
        }
        return;
    }
    
    _last_request_time = std::chrono::steady_clock::now();
    auto packet = LobbyPacket::createJoinRoomRequest(roomId);
    sendPacket(packet);
    std::cout << "[ClientHub] Join room requested: " << roomId << std::endl;
}

void ClientHub::update() {
    // Poll io_context to process async operations
    _io_context.poll();
}

void ClientHub::startAsyncRead() {
    if (!isConnected()) return;
    
    _socket.async_read_some(
        boost::asio::buffer(_recv_buffer),
        [this](const boost::system::error_code& error, size_t bytes_transferred) {
            handleRead(error, bytes_transferred);
        }
    );
}

void ClientHub::handleRead(const boost::system::error_code& error, size_t bytes_transferred) {
    if (error) {
        std::cerr << "[ClientHub] Read error: " << error.message() << std::endl;
        _connected = false;
        
        if (_error_callback) {
            _error_callback("Connection lost: " + error.message());
        }
        return;
    }
    
    // Parse packet
    std::vector<uint8_t> data(_recv_buffer.begin(), _recv_buffer.begin() + bytes_transferred);
    auto packet = _packet_manager.parsePacket(data);
    
    if (packet) {
        processPacket(std::move(packet));  // Fixed: use std::move for unique_ptr
    }
    
    // Continue reading
    startAsyncRead();
}

void ClientHub::processPacket(std::unique_ptr<IPacket> packet) {
    // Calculate RTT for responses
    auto now = std::chrono::steady_clock::now();
    auto duration = std::chrono::duration_cast<std::chrono::microseconds>(now - _last_request_time);
    _last_rtt_ms = duration.count() / 1000.0f; // Convert to milliseconds
    
    // Update average RTT (exponential moving average)
    if (_rtt_sample_count == 0) {
        _avg_rtt_ms = _last_rtt_ms;
    } else {
        _avg_rtt_ms = 0.8f * _avg_rtt_ms + 0.2f * _last_rtt_ms; // 80% old, 20% new
    }
    _rtt_sample_count++;
    
    switch (packet->getType()) {
        case PacketType::LOGIN_RESPONSE: {
            auto loginResp = dynamic_cast<LoginResponsePacket*>(packet.get());
            if (loginResp) {
                _authenticated = loginResp->success;
                
                if (_login_callback) {
                    _login_callback(loginResp->success, loginResp->message);
                }
                
                std::cout << "[ClientHub] Login " 
                          << (loginResp->success ? "SUCCESS" : "FAILED") 
                          << ": " << loginResp->message << std::endl;
            }
            break;
        }
        
        case PacketType::LOBBY: {
            auto lobbyPacket = dynamic_cast<LobbyPacket*>(packet.get());
            if (!lobbyPacket) break;
            
            switch (lobbyPacket->action) {
                case LobbyAction::ROOM_LIST:
                    if (_room_list_callback) {
                        _room_list_callback(lobbyPacket->rooms);
                    }
                    std::cout << "[ClientHub] Room list received: " 
                              << lobbyPacket->rooms.size() << " rooms" << std::endl;
                    break;
                    
                case LobbyAction::ROOM_CREATED:
                    if (_room_created_callback) {
                        _room_created_callback(lobbyPacket->roomId, lobbyPacket->roomPort);
                    }
                    std::cout << "[ClientHub] Room created: " << lobbyPacket->roomId 
                              << " on port " << lobbyPacket->roomPort << std::endl;
                    break;
                    
                case LobbyAction::ROOM_JOINED:
                    if (_room_joined_callback) {
                        _room_joined_callback(lobbyPacket->roomId, lobbyPacket->roomPort);
                    }
                    std::cout << "[ClientHub] Room joined: " << lobbyPacket->roomId 
                              << " on port " << lobbyPacket->roomPort << std::endl;
                    break;
                    
                case LobbyAction::ERROR:
                    if (_error_callback) {
                        _error_callback(lobbyPacket->errorMessage);
                    }
                    std::cerr << "[ClientHub] Error: " << lobbyPacket->errorMessage << std::endl;
                    break;
                    
                default:
                    break;
            }
            break;
        }
        
        case PacketType::ROOMCONNECTION: {
            auto roomPacket = dynamic_cast<RoomPacket*>(packet.get());
            if (roomPacket) {
                // The server created a room and sent us the port
                if (_room_created_callback) {
                    _room_created_callback(0, roomPacket->port);
                }
                std::cout << "[ClientHub] Room connection port received: " << roomPacket->port << std::endl;
            }
            break;
        }
        
        default:
            std::cout << "[ClientHub] Received packet type: " 
                      << static_cast<int>(packet->getType()) << std::endl;
            break;
    }
}

void ClientHub::sendPacket(const IPacket& packet) {
    if (!isConnected()) {
        std::cerr << "[ClientHub] Cannot send: not connected!" << std::endl;
        return;
    }
    
    try {
        auto data = _packet_manager.buildPacket(packet);
        boost::asio::write(_socket, boost::asio::buffer(data));
        std::cout << "[ClientHub] Sent packet type " << static_cast<int>(packet.getType()) 
                  << " (" << data.size() << " bytes)" << std::endl;
    } catch (std::exception& e) {
        std::cerr << "[ClientHub] Send error: " << e.what() << std::endl;
        _connected = false;
    }
}