/*
** EPITECH PROJECT, 2025
** Networking [WSL: Ubuntu]
** File description:
** ClientRoom
*/

#ifndef CLIENTROOM_HPP_
#define CLIENTROOM_HPP_

#include <boost/asio.hpp>
#include <iostream>
#include <dlfcn.h>
#include <memory>
#include <map>
#include <chrono>
#include "../../RType-Game/Packets/InstanceGame.hpp"
#include "../../RType-Game/Packets/IPacket.hpp"
#include "../../RType-Game/Packets/GameStatePacket.hpp"
#include "../../RType-Game/Packets/InputPacket.hpp"
#include "../../RType-Game/Packets/PingPacket.hpp"
#include "../../RType-Game/Packets/PongPacket.hpp"
#include "../../RType-Game/Packets/StartGamePacket.hpp"
#include "../../RType-Game/Packets/ReadyPacket.hpp"
#include "../../RType-Game/Packets/RTypeGame.hpp"
#include "../PacketsManager.hpp"
#include "../../GameEngine/Graphic/back_lib/IGraphicsBackend.hpp"

class ClientRoom {
public:
    ClientRoom(boost::asio::io_context& io_context, const std::string& host, short port);
    ~ClientRoom();

    // Lance la boucle de jeu principale (update + render).
    void run();
    
    // Envoie un signal READY au serveur (quand le joueur appuie sur START dans le lobby)
    void sendReady();

private:
    // Démarre la boucle de réception en continu
    void start_receive();

    // Démarre la boucle d'envoi périodique
    void start_send();

    // Envoie un PING au serveur toutes les 2 secondes
    void sendPing();
    
    // Envoie un INPUT initial pour que le serveur crée l'entité joueur
    void sendInitialInput();

    // Traite les paquets reçus
    void process_packet(std::shared_ptr<IPacket> packet);

    boost::asio::ip::udp::socket _socket;
    boost::asio::ip::udp::endpoint _server_endpoint;
    std::vector<uint8_t> _recv_buffer{std::vector<uint8_t>(1024)};
    boost::asio::steady_timer _send_timer; // Timer pour la boucle d'envoi

    graphics::IGraphicsBackend* _backend;
    std::unique_ptr<InstanceGame> _instance_game;
    PacketsManager _manager;

    uint32_t _next_ping_id;
    std::chrono::steady_clock::time_point _last_ping_time;
    std::chrono::steady_clock::time_point _last_pong_time;
    std::map<uint32_t, std::chrono::steady_clock::time_point> _pending_pings;
    float _current_rtt;  // En millisecondes
};

#endif /* !CLIENTROOM_HPP_ */