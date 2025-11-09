#!/bin/bash

echo "🔨 Compiling Graphical Lobby Client..."

g++ -o graphical_lobby \
    Networking/client/main_graphical_client.cpp \
    Networking/client/ClientHub.cpp \
    Networking/PacketsManager.cpp \
    Networking/compress.cpp \
    Networking/encrypt.cpp \
    RType-Game/Packets/LobbyPacket.cpp \
    RType-Game/Packets/GameStatePacket.cpp \
    RType-Game/Packets/InputPacket.cpp \
    RType-Game/Packets/AckPacket.cpp \
    RType-Game/Packets/SpawnPacket.cpp \
    RType-Game/Packets/DestroyPacket.cpp \
    RType-Game/States/LobbyState.cpp \
    -I. \
    -I./Networking \
    -I./RType-Game \
    -I./GameEngine/Graphic/back_lib \
    -I./GameEngine/Graphic/Components/hpp \
    -lsfml-graphics \
    -lsfml-window \
    -lsfml-system \
    -lboost_system \
    -llz4 \
    -pthread \
    -std=c++17

if [ $? -eq 0 ]; then
    echo "✅ Compilation successful!"
    echo ""
    echo "Usage: ./graphical_lobby <server_port>"
    echo "Example: ./graphical_lobby 44171"
else
    echo "❌ Compilation failed!"
    exit 1
fi
