/*
** EPITECH PROJECT, 2025
** Rebirth [WSL: Ubuntu]
** File description:
** PacketsFactory
*/

#ifndef PACKETSFACTORY_HPP_
#define PACKETSFACTORY_HPP_
#include <unordered_map>
#include <functional>
#include <memory>
#include "../RType-Game/Packets/IPacket.hpp"

class PacketsFactory {
    public:
        using Creator = std::function<std::unique_ptr<IPacket>()>;

        template<typename T> void registerPacket()
        {
            _creators[static_cast<uint8_t>(T().getType())] = []()
            {
                return std::make_unique<T>();
            };
        }

        std::unique_ptr<IPacket> createPacket(uint8_t type) const
        {
            auto it = _creators.find(type);

            if (it != _creators.end())
                return it->second();
            return nullptr;
        }
    private:
        std::unordered_map<uint8_t, Creator> _creators;
};

#endif /* !PACKETSFACTORY_HPP_ */
