/*
** EPITECH PROJECT, 2025
** Rebirth [WSL: Ubuntu]
** File description:
** main
*/

#include "RoomManager.hpp"

int main(int ac, char **av)
{
    std::cout << "[SERVER HUB]: start" << std::endl;
    RoomMangager r;
    for (int x{0}; x < 3; x++)
        r.AddRoom();
    // r.RemoveSpecificRoom(0);
    // r.RemoveAllRoom();
    // for (int x{0}; x < 1; x++)
    //     r.AddRoom();
    // r.RemoveAllRoom();
    std::cout << "[SERVER HUB]: end" << std::endl;
    // usleep(2000);
    return 0;
}
