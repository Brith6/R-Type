/*
** EPITECH PROJECT, 2025
** Rebirth [WSL: Ubuntu]
** File description:
** PacketsManager
*/

#ifndef PACKETSMANAGER_HPP_
#define PACKETSMANAGER_HPP_
#include <vector>
#include <iostream>
#include <memory>
#include <chrono>
// #include "Packets.hpp"
#include "PacketsFactory.hpp"

class PacketsManager {
    public:
        PacketsManager();
        ~PacketsManager();
        std::vector<uint8_t> buildPacket(const IPacket &packet);
        std::unique_ptr<IPacket> parsePacket(std::vector<uint8_t> &data);
        
        // Performance metrics
        void recordPacketSent(size_t bytes);
        void recordPacketReceived(size_t bytes);
        void printStats() const;
        
    protected:
    private:
        PacketsFactory _factory;
        
        // Bandwidth tracking
        uint64_t _total_bytes_sent{0};
        uint64_t _total_bytes_received{0};
        uint32_t _packets_sent{0};
        uint32_t _packets_received{0};
        std::chrono::steady_clock::time_point _start_time;
};

#endif /* !PACKETSMANAGER_HPP_ */
