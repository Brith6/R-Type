/*
** EPITECH PROJECT, 2025
** Rebirth [WSL: Ubuntu]
** File description:
** main
*/

#include "../RoomManager.hpp"

int main(int ac, char **av)
{
    std::cout << "[SERVER HUB]: start" << std::endl;
    RoomMangager r;
    for (int x{0}; x < 1; x++) {
        InitRoom data = {.worker_threads = 4, .file_process = "Room[" + std::to_string(x) + std::string("].proc"),  .port = 0};
        r.AddRoom(data);
        DataRoom d;
        std::ifstream file(data.file_process, std::ios::binary);

        if (file.is_open()) {
            file.read(reinterpret_cast<char *>(&d), sizeof(d));
            std::cout << "[SERVER ROOM][" << d.idx << "] : port = " << d.port << std::endl;
            file.close();
        }
    }
    // r.RemoveSpecificRoom(4);
    // r.RemoveAllRoom();
    // for (int x{0}; x < 1; x++)
    //     r.AddRoom();
    // r.RemoveAllRoom();
    std::cout << "[SERVER HUB]: end" << std::endl;
    return 0;
}
