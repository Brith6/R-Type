/**
 * Test simple du ClientHub et LobbyState
 */
#include "Networking/client/ClientHub.hpp"
#include <iostream>
#include <thread>
#include <chrono>

int main() {
    boost::asio::io_context io_context;
    
    ClientHub hub(io_context);
    
    // Setup callbacks
    hub.setLoginCallback([](bool success, const std::string& msg) {
        std::cout << "Login: " << (success ? "SUCCESS" : "FAIL") << " - " << msg << std::endl;
    });
    
    hub.setRoomListCallback([](const std::vector<RoomInfo>& rooms) {
        std::cout << "Room list received: " << rooms.size() << " rooms" << std::endl;
    });
    
    hub.setErrorCallback([](const std::string& error) {
        std::cerr << "Error: " << error << std::endl;
    });
    
    // Connect
    if (!hub.connect("localhost", 4242)) {
        std::cerr << "Failed to connect!" << std::endl;
        return 1;
    }
    
    // Login
    hub.login("TestPlayer", "password123");
    
    // Poll for 5 seconds
    for (int i = 0; i < 50; i++) {
        hub.update();
        std::this_thread::sleep_for(std::chrono::milliseconds(100));
    }
    
    hub.disconnect();
    
    std::cout << "Test completed!" << std::endl;
    return 0;
}
