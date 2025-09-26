/*
** EPITECH PROJECT, 2025
** G-CPP-500-COT-5-1-rtype-2 [WSL: Ubuntu]
** File description:
** client_system
*/

#include "client_system.hpp"

UDPClient::UDPClient()
{
    return;
}

UDPClient::~UDPClient()
{
    return;
}

namespace systems {
    void client_system(registry &r)
    {
        return;
    }
}

extern "C" void register_system(registry &r)
{
    r.add_system(systems::client_system);
    return;
}