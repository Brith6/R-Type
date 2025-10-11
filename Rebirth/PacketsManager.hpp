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
// #include "Packets.hpp"
#include "PacketsFactory.hpp"

class PacketsManager {
    public:
        PacketsManager();
        ~PacketsManager();
        std::vector<uint8_t> buildPacket(const IPackets &packet);
        std::unique_ptr<IPackets> parsePacket(std::vector<uint8_t> &data);
    protected:
    private:
        PacketsFactory _factory;
};

#endif /* !PACKETSMANAGER_HPP_ */
