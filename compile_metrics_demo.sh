#!/bin/bash

echo "🔨 Compiling Network Metrics Demo..."

g++ -o metrics_demo \
    Networking/client/main_metrics_demo.cpp \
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
    -I. \
    -I./Networking \
    -I./RType-Game \
    -lboost_system \
    -llz4 \
    -pthread \
    -std=c++17

if [ $? -eq 0 ]; then
    echo "✅ Compilation successful!"
    echo ""
    echo "Usage: ./metrics_demo <server_port>"
    echo "Example: ./metrics_demo 37837"
else
    echo "❌ Compilation failed!"
    exit 1
fi
