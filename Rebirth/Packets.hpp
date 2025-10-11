/*
** EPITECH PROJECT, 2025
** Rebirth [WSL: Ubuntu]
** File description:
** Packets
*/

#ifndef PACKETS_HPP_
#include <vector>
#include <cstdint>

enum class PacketType : uint8_t {
    LOGIN = 0,
    MESSAGE
};

class IPackets {
    public:
        virtual ~IPackets() = default;
        virtual PacketType getType() const = 0;
        virtual std::vector<uint8_t> serialize() const = 0;
        virtual void deserialize(const std::vector<uint8_t> &data) = 0;
};

#endif /* !PACKETS_HPP_ */
