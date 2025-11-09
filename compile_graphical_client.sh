#!/bin/bash

echo "=== Compilation Client Graphique Lobby ==="

# Check if server is compiled
if [ ! -f "r-type_server" ]; then
    echo "❌ Le serveur n'est pas compilé!"
    echo "Compile le serveur d'abord avec: make"
    exit 1
fi

echo "📦 Compilation du client graphique..."

g++ -std=c++17 -o graphical_lobby_client \
    Networking/client/main_graphical_client.cpp \
    Networking/client/ClientHub.cpp \
    RType-Game/States/LobbyState.cpp \
    Networking/PacketsManager.cpp \
    Networking/compress.cpp \
    Networking/encrypt.cpp \
    RType-Game/Packets/LobbyPacket.cpp \
    RType-Game/Packets/AckPacket.cpp \
    RType-Game/Packets/SpawnPacket.cpp \
    RType-Game/Packets/DestroyPacket.cpp \
    RType-Game/Packets/InputPacket.cpp \
    RType-Game/Packets/GameStatePacket.cpp \
    RType-Game/Packets/PingPacket.cpp \
    RType-Game/Packets/PongPacket.cpp \
    -I. \
    -lboost_system -pthread -llz4 \
    -lsfml-graphics -lsfml-window -lsfml-system

if [ $? -eq 0 ]; then
    echo "✅ Compilation réussie!"
    echo ""
    echo "Pour tester:"
    echo "  Terminal 1: ./r-type_server"
    echo "  Terminal 2: ./graphical_lobby_client <port>"
    echo ""
    echo "Contrôles:"
    echo "  ↑/↓ : Naviguer dans la liste"
    echo "  Enter : Sélectionner/Créer/Rejoindre"
    echo "  ESC : Quitter"
else
    echo "❌ Erreur de compilation"
    exit 1
fi
