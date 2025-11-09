/**
 * @file main_metrics_demo.cpp
 * @brief Démo des métriques réseau avec affichage en temps réel
 * 
 * Ce programme démontre le système de métriques réseau :
 * - RTT (Round Trip Time) moyen et instantané
 * - Bande passante upload/download
 * - Nombre de packets envoyés/reçus
 * - Taille moyenne des packets
 * 
 * Compile: ./compile_metrics_demo.sh
 * Usage: ./metrics_demo <server_port>
 */

#include "ClientHub.hpp"
#include <iostream>
#include <thread>
#include <chrono>
#include <iomanip>

// ANSI colors for terminal
#define COLOR_RESET   "\033[0m"
#define COLOR_GREEN   "\033[32m"
#define COLOR_YELLOW  "\033[33m"
#define COLOR_BLUE    "\033[34m"
#define COLOR_CYAN    "\033[36m"
#define COLOR_BOLD    "\033[1m"

void clearScreen() {
    std::cout << "\033[2J\033[1;1H"; // Clear screen and move cursor to top
}

void printMetricsUI(const ClientHub& hub) {
    clearScreen();
    
    auto metrics = hub.getNetworkMetrics();
    float rtt = hub.getAverageRTT();
    float last_rtt = hub.getLastRTT();
    
    std::cout << COLOR_BOLD << COLOR_CYAN;
    std::cout << "╔════════════════════════════════════════════════════════════╗\n";
    std::cout << "║           NETWORK METRICS DASHBOARD - R-TYPE              ║\n";
    std::cout << "╚════════════════════════════════════════════════════════════╝\n";
    std::cout << COLOR_RESET;
    
    // RTT Section
    std::cout << COLOR_BOLD << COLOR_GREEN << "\n📡 LATENCY (RTT)\n" << COLOR_RESET;
    std::cout << "├─ Current RTT:    " << COLOR_YELLOW << std::fixed << std::setprecision(2) 
              << last_rtt << " ms" << COLOR_RESET << "\n";
    std::cout << "├─ Average RTT:    " << COLOR_YELLOW << std::fixed << std::setprecision(2) 
              << rtt << " ms" << COLOR_RESET << "\n";
    
    // Quality indicator
    std::string quality;
    std::string quality_color;
    if (rtt < 20) {
        quality = "EXCELLENT ★★★★★";
        quality_color = COLOR_GREEN;
    } else if (rtt < 50) {
        quality = "GOOD ★★★★";
        quality_color = COLOR_GREEN;
    } else if (rtt < 100) {
        quality = "ACCEPTABLE ★★★";
        quality_color = COLOR_YELLOW;
    } else {
        quality = "POOR ★";
        quality_color = "\033[31m"; // Red
    }
    std::cout << "└─ Connection:    " << quality_color << quality << COLOR_RESET << "\n";
    
    // Bandwidth Section
    std::cout << COLOR_BOLD << COLOR_BLUE << "\n📊 BANDWIDTH\n" << COLOR_RESET;
    std::cout << "├─ Upload:         " << COLOR_CYAN << std::fixed << std::setprecision(2) 
              << metrics.bandwidth_up_kbps << " KB/s" << COLOR_RESET << "\n";
    std::cout << "└─ Download:       " << COLOR_CYAN << std::fixed << std::setprecision(2) 
              << metrics.bandwidth_down_kbps << " KB/s" << COLOR_RESET << "\n";
    
    // Packets Section
    std::cout << COLOR_BOLD << COLOR_GREEN << "\n📦 PACKETS\n" << COLOR_RESET;
    std::cout << "├─ Sent:           " << COLOR_YELLOW << metrics.packets_sent << COLOR_RESET << "\n";
    std::cout << "├─ Received:       " << COLOR_YELLOW << metrics.packets_received << COLOR_RESET << "\n";
    std::cout << "├─ Avg size (up):  " << COLOR_CYAN << std::fixed << std::setprecision(1) 
              << metrics.avg_packet_size_sent << " bytes" << COLOR_RESET << "\n";
    std::cout << "└─ Avg size (down):" << COLOR_CYAN << std::fixed << std::setprecision(1) 
              << metrics.avg_packet_size_recv << " bytes" << COLOR_RESET << "\n";
    
    // Data Transfer Section
    std::cout << COLOR_BOLD << COLOR_BLUE << "\n💾 DATA TRANSFER\n" << COLOR_RESET;
    std::cout << "├─ Total sent:     " << COLOR_CYAN 
              << (metrics.total_bytes_sent / 1024.0) << " KB" << COLOR_RESET << "\n";
    std::cout << "├─ Total received: " << COLOR_CYAN 
              << (metrics.total_bytes_received / 1024.0) << " KB" << COLOR_RESET << "\n";
    std::cout << "└─ Total data:     " << COLOR_CYAN 
              << ((metrics.total_bytes_sent + metrics.total_bytes_received) / 1024.0) 
              << " KB" << COLOR_RESET << "\n";
    
    // Session Info
    std::cout << COLOR_BOLD << COLOR_GREEN << "\n⏱️  SESSION\n" << COLOR_RESET;
    std::cout << "└─ Uptime:         " << COLOR_YELLOW << std::fixed << std::setprecision(1) 
              << metrics.uptime_seconds << " s" << COLOR_RESET << "\n";
    
    std::cout << "\n" << COLOR_BOLD << "Press Ctrl+C to exit" << COLOR_RESET << "\n";
}

int main(int argc, char* argv[]) {
    if (argc != 2) {
        std::cerr << "Usage: " << argv[0] << " <server_port>" << std::endl;
        return 1;
    }
    
    short port = std::atoi(argv[1]);
    
    std::cout << COLOR_BOLD << COLOR_GREEN 
              << "🚀 Network Metrics Demo - R-Type Lobby Client\n" 
              << COLOR_RESET << std::endl;
    
    boost::asio::io_context io_context;
    ClientHub hub(io_context);
    
    // Setup callbacks
    hub.setLoginCallback([](bool success, const std::string& msg) {
        // Silent
    });
    
    hub.setRoomListCallback([](const std::vector<RoomInfo>& rooms) {
        // Silent
    });
    
    hub.setRoomCreatedCallback([](uint32_t id, uint16_t port) {
        // Silent
    });
    
    hub.setRoomJoinedCallback([](uint32_t id, uint16_t port) {
        // Silent
    });
    
    hub.setErrorCallback([](const std::string& error) {
        // Silent
    });
    
    // Connect
    std::cout << "Connecting to 127.0.0.1:" << port << "..." << std::endl;
    if (!hub.connect("127.0.0.1", port)) {
        std::cerr << COLOR_BOLD << "\033[31m" << "❌ Connection failed!" 
                  << COLOR_RESET << std::endl;
        return 1;
    }
    
    std::cout << COLOR_GREEN << "✅ Connected!" << COLOR_RESET << std::endl;
    std::this_thread::sleep_for(std::chrono::milliseconds(500));
    
    // Login
    hub.login("MetricsUser", "test123");
    hub.update();
    std::this_thread::sleep_for(std::chrono::milliseconds(500));
    
    // Main loop: perform operations and display metrics
    int iteration = 0;
    while (true) {
        // Perform various operations to generate traffic
        if (iteration % 4 == 0) {
            hub.requestRoomList();
        } else if (iteration % 4 == 1) {
            hub.createRoom("MetricsRoom" + std::to_string(iteration));
        } else if (iteration % 4 == 2) {
            hub.requestRoomList();
        } else {
            hub.joinRoom(1000); // Try to join default room
        }
        
        // Update network
        hub.update();
        std::this_thread::sleep_for(std::chrono::milliseconds(100));
        hub.update();
        
        // Display metrics dashboard
        printMetricsUI(hub);
        
        // Wait before next iteration
        std::this_thread::sleep_for(std::chrono::seconds(2));
        
        iteration++;
        
        // Stop after 30 iterations (1 minute)
        if (iteration > 30) {
            break;
        }
    }
    
    // Final stats
    clearScreen();
    std::cout << COLOR_BOLD << COLOR_CYAN 
              << "╔════════════════════════════════════════════════════════════╗\n";
    std::cout << "║                    FINAL STATISTICS                        ║\n";
    std::cout << "╚════════════════════════════════════════════════════════════╝\n";
    std::cout << COLOR_RESET << "\n";
    
    hub.printNetworkStats();
    
    std::cout << "\n" << COLOR_GREEN << "✅ Demo completed successfully!" 
              << COLOR_RESET << std::endl;
    
    hub.disconnect();
    return 0;
}
