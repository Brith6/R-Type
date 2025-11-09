/**
 * Test simple du Lobby Client
 * Usage: ./lobby_client_test [port]
 * Compile: voir GUIDE_LOBBY_UI_CORRECTED.md section "Tests"
 */
#include "ClientHub.hpp"
#include <iostream>
#include <thread>
#include <chrono>

int main(int argc, char** argv) {
    std::cout << "=== LOBBY CLIENT TEST ===" << std::endl;
    
    // Parse port from command line
    unsigned short port = 4242;  // Default port
    
    if (argc > 1) {
        try {
            port = static_cast<unsigned short>(std::stoi(argv[1]));
            std::cout << "Using port from argument: " << port << std::endl;
        } catch (...) {
            std::cerr << "Invalid port number, using default: " << port << std::endl;
        }
    } else {
        std::cout << "Usage: " << argv[0] << " <port>" << std::endl;
        std::cout << "Example from server output:" << std::endl;
        std::cout << "  [SERVER HUB]: Creation (Port = 42861)" << std::endl;
        std::cout << "  Then run: " << argv[0] << " 42861" << std::endl;
        std::cout << "\nUsing default port: " << port << std::endl;
    }
    
    boost::asio::io_context io_context;
    ClientHub hub(io_context);
    
    // Setup callbacks
    hub.setLoginCallback([](bool success, const std::string& msg) {
        std::cout << "✅ Login: " << (success ? "SUCCESS" : "FAIL") << " - " << msg << std::endl;
    });
    
    hub.setRoomListCallback([](const std::vector<RoomInfo>& rooms) {
        std::cout << "✅ Room list received: " << rooms.size() << " rooms" << std::endl;
        for (const auto& room : rooms) {
            std::cout << "  - Room " << room.roomId << ": " << room.roomName 
                      << " (" << (int)room.currentPlayers << "/" << (int)room.maxPlayers << ")"
                      << " Port: " << room.port << std::endl;
        }
    });
    
    hub.setRoomCreatedCallback([](uint32_t roomId, uint16_t port) {
        std::cout << "✅ Room created! ID: " << roomId << " Port: " << port << std::endl;
    });
    
    hub.setRoomJoinedCallback([](uint32_t roomId, uint16_t port) {
        std::cout << "✅ Room joined! ID: " << roomId << " Port: " << port << std::endl;
    });
    
    hub.setErrorCallback([](const std::string& error) {
        std::cerr << "❌ Error: " << error << std::endl;
    });
    
    // Connect to server
    std::cout << "\n[1] Connecting to 127.0.0.1:" << port << "..." << std::endl;
    if (!hub.connect("127.0.0.1", port)) {
        std::cerr << "Failed to connect! Is the server running?" << std::endl;
        std::cerr << "Make sure to use the correct port from server output:" << std::endl;
        std::cerr << "  Example: " << argv[0] << " 42861" << std::endl;
        return 1;
    }
    
    // Login
    std::cout << "[2] Logging in as TestPlayer..." << std::endl;
    hub.login("TestPlayer", "password123");
    
    // Wait for login response
    for (int i = 0; i < 10; i++) {
        hub.update();
        std::this_thread::sleep_for(std::chrono::milliseconds(100));
    }
    
    // Request room list
    std::cout << "\n[3] Requesting room list..." << std::endl;
    hub.requestRoomList();
    
    // Wait for room list
    for (int i = 0; i < 10; i++) {
        hub.update();
        std::this_thread::sleep_for(std::chrono::milliseconds(100));
    }
    
    // Create a test room
    std::cout << "\n[4] Creating room 'TestRoom'..." << std::endl;
    hub.createRoom("TestRoom");
    
    // Wait for room creation
    uint32_t createdRoomId = 0;
    for (int i = 0; i < 10; i++) {
        hub.update();
        std::this_thread::sleep_for(std::chrono::milliseconds(100));
    }
    
    // Try to join the first room from the list (should be room 1000)
    std::cout << "\n[5] Joining room 1000..." << std::endl;
    hub.joinRoom(1000);
    
    // Wait for join response
    for (int i = 0; i < 10; i++) {
        hub.update();
        std::this_thread::sleep_for(std::chrono::milliseconds(100));
    }
    
    // Disconnect
    std::cout << "\n[6] Disconnecting..." << std::endl;
    
    // Display network metrics
    std::cout << "\n=== NETWORK METRICS ===" << std::endl;
    auto metrics = hub.getNetworkMetrics();
    std::cout << "Average RTT: " << hub.getAverageRTT() << " ms" << std::endl;
    std::cout << "Last RTT: " << hub.getLastRTT() << " ms" << std::endl;
    std::cout << "Packets sent: " << metrics.packets_sent << std::endl;
    std::cout << "Packets received: " << metrics.packets_received << std::endl;
    std::cout << "Bandwidth (up): " << metrics.bandwidth_up_kbps << " KB/s" << std::endl;
    std::cout << "Bandwidth (down): " << metrics.bandwidth_down_kbps << " KB/s" << std::endl;
    
    // Detailed stats
    hub.printNetworkStats();
    
    hub.disconnect();
    
    std::cout << "\n=== TEST COMPLETED ===" << std::endl;
    return 0;
}
