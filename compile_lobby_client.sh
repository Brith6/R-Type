#!/bin/bash

# Script de compilation du Lobby Client
# Usage: ./compile_lobby_client.sh

echo "=== Compilation Lobby Client ==="

# Couleurs
GREEN='\033[0;32m'
RED='\033[0;31m'
NC='\033[0m' # No Color

# Vérifier que le serveur est compilé
if [ ! -f "r-type_server" ]; then
    echo -e "${RED}❌ Le serveur n'est pas compilé!${NC}"
    echo "Compile le serveur d'abord avec: make"
    exit 1
fi

# Compiler le test simple du lobby
echo "📦 Compilation du test lobby..."
g++ -std=c++17 -I. -o lobby_client_test \
    Networking/client/main_lobby_test.cpp \
    Networking/client/ClientHub.cpp \
    Networking/PacketsManager.cpp \
    Networking/compress.cpp \
    Networking/encrypt.cpp \
    RType-Game/Packets/LobbyPacket.cpp \
    RType-Game/Packets/AckPacket.cpp \
    RType-Game/Packets/SpawnPacket.cpp \
    RType-Game/Packets/DestroyPacket.cpp \
    RType-Game/Packets/InputPacket.cpp \
    RType-Game/Packets/GameStatePacket.cpp \
    -lboost_system -pthread -llz4

if [ $? -eq 0 ]; then
    echo -e "${GREEN}✅ Compilation réussie!${NC}"
    echo ""
    echo "Pour tester:"
    echo "  Terminal 1: ./r-type_server"
    echo "  Terminal 2: ./lobby_client_test"
else
    echo -e "${RED}❌ Erreur de compilation${NC}"
    exit 1
fi
