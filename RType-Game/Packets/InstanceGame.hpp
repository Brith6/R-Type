/*
** EPITECH PROJECT, 2025
** G-CPP-500-COT-5-1-rtype-2
** File description:
** InstanceGame
*/

#ifndef INSTANCEGAME_HPP_
#define INSTANCEGAME_HPP_

#include <vector>
#include "IPacket.hpp"

class InstanceGame {
public:
    virtual ~InstanceGame() = default;
    
    virtual void start() = 0;
    virtual void stop() = 0;
    virtual std::vector<IPacket*> getData() = 0;
    virtual void setData(std::vector<IPacket*> listData) = 0;
};

#endif /* !INSTANCEGAME_HPP_ */