#pragma once

#include <boost/asio.hpp>
#include "../PacketsManager.hpp"
#include "../LoginPackets.hpp"
#include "../../RType-Game/Packets/LobbyPacket.hpp"
#include <functional>
#include <memory>
#include <chrono>

/**
 * @brief Client TCP pour communication avec ServerHub
 * Architecture miroir de ServerHub côté client
 */
class ClientHub {
public:
    ClientHub(boost::asio::io_context& io_context);
    ~ClientHub();
    
    // Connexion
    bool connect(const std::string& host, unsigned short port = 4242);
    void disconnect();
    bool isConnected() const;
    bool isAuthenticated() const { return _authenticated; }
    
    // Authentification
    void login(const std::string& username, const std::string& password);
    
    // Lobby actions
    void requestRoomList();
    void createRoom(const std::string& roomName);
    void joinRoom(uint32_t roomId);
    
    // Callbacks pour réponses serveur
    using LoginCallback = std::function<void(bool success, const std::string& message)>;
    using RoomListCallback = std::function<void(const std::vector<RoomInfo>& rooms)>;
    using RoomCreatedCallback = std::function<void(uint32_t roomId, uint16_t port)>;
    using RoomJoinedCallback = std::function<void(uint32_t roomId, uint16_t port)>;
    using ErrorCallback = std::function<void(const std::string& error)>;
    
    void setLoginCallback(LoginCallback callback) { _login_callback = callback; }
    void setRoomListCallback(RoomListCallback callback) { _room_list_callback = callback; }
    void setRoomCreatedCallback(RoomCreatedCallback callback) { _room_created_callback = callback; }
    void setRoomJoinedCallback(RoomJoinedCallback callback) { _room_joined_callback = callback; }
    void setErrorCallback(ErrorCallback callback) { _error_callback = callback; }
    
    // Processing (à appeler dans la game loop)
    void update();
    
    // Network metrics
    PacketsManager::NetworkMetrics getNetworkMetrics() const { return _packet_manager.getMetrics(); }
    float getAverageRTT() const { return _avg_rtt_ms; }
    float getLastRTT() const { return _last_rtt_ms; }
    void printNetworkStats() const { _packet_manager.printStats(); }

private:
    void startAsyncRead();
    void handleRead(const boost::system::error_code& error, size_t bytes_transferred);
    void processPacket(std::unique_ptr<IPacket> packet);
    void sendPacket(const IPacket& packet);
    
    boost::asio::io_context& _io_context;
    boost::asio::ip::tcp::socket _socket;
    PacketsManager _packet_manager;
    
    std::vector<uint8_t> _recv_buffer;
    bool _connected;
    bool _authenticated;
    
    // Callbacks
    LoginCallback _login_callback;
    RoomListCallback _room_list_callback;
    RoomCreatedCallback _room_created_callback;
    RoomJoinedCallback _room_joined_callback;
    ErrorCallback _error_callback;
    
    // RTT tracking
    std::chrono::steady_clock::time_point _last_request_time;
    float _last_rtt_ms;
    float _avg_rtt_ms;
    uint32_t _rtt_sample_count;
};