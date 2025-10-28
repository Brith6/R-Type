# 🔧 Fixes Rapides - Track #2 Networking

## 1. ⚡ Fix Sequence Numbers (30 minutes)

### Étape 1 : Modifier `RType-Game/Packets/RTypeGame.hpp`

Ajouter le membre :
```cpp
class RTypeGame : public InstanceGame {
private:
    uint32_t _inputSequence = 0;      // AJOUTER ICI
    uint32_t _myPlayerId = 0;         // AJOUTER ICI
    // ... reste du code
};
```

### Étape 2 : Modifier `RType-Game/Packets/RTypeGame.cpp`

Ligne 280-281, remplacer :
```cpp
// ❌ AVANT
inputPkt->playerId = 0;  // TODO: Récupérer le vrai ID du joueur
inputPkt->sequence = 0;  // TODO: Incrémenter le numéro de séquence
```

Par :
```cpp
// ✅ APRÈS
inputPkt->playerId = _myPlayerId;
inputPkt->sequence = _inputSequence++;
std::cout << "[CLIENT] Sending input seq=" << inputPkt->sequence << std::endl;
```

### Étape 3 : Modifier `Networking/server/ServerRoom.hpp`

Ajouter :
```cpp
class ServerRoom {
private:
    // Ajouter cette map pour tracker les séquences par client
    std::map<boost::asio::ip::udp::endpoint, uint32_t> _lastReceivedSequence;
    std::map<boost::asio::ip::udp::endpoint, uint32_t> _packetsLost;
};
```

### Étape 4 : Modifier `Networking/server/ServerRoom.cpp`

Dans `process_packet()`, ajouter après la ligne 48 :
```cpp
if (packets->getType() == PacketType::INPUT) {
    auto game_state = dynamic_cast<InputPacket *>(packets.get());
    if (game_state) {
        uint32_t receivedSeq = game_state->sequence;
        uint32_t& lastSeq = _lastReceivedSequence[client_ep];
        
        // ✅ Détection de duplication
        if (receivedSeq <= lastSeq && lastSeq != 0) {
            std::cerr << "[SERVER] Duplicate packet seq=" << receivedSeq 
                     << " (last=" << lastSeq << "), ignoring" << std::endl;
            return;
        }
        
        // ✅ Détection de perte
        if (receivedSeq > lastSeq + 1) {
            uint32_t lost = receivedSeq - lastSeq - 1;
            _packetsLost[client_ep] += lost;
            std::cerr << "[SERVER] Lost " << lost << " packets from " 
                     << client_ep << " (total lost: " << _packetsLost[client_ep] << ")" << std::endl;
        }
        
        lastSeq = receivedSeq;
        std::cout << "[SERVER] Received input seq=" << receivedSeq << std::endl;
        
        // Reste du code...
        auto game_state_copy = new InputPacket(*game_state);
        _instance_game->setData({game_state_copy});
    }
}
```

**Test :**
```bash
# Compiler
cd build && cmake .. && make

# Lancer serveur
./r-type_server

# Lancer client
./r-type_client

# Vérifier les logs : doit afficher "Sending input seq=X"
```

---

## 2. 🔧 Fix Multi-clients (1 heure)

### Étape 1 : Modifier `Networking/server/ServerRoom.hpp`

Remplacer :
```cpp
// ❌ AVANT
std::vector<std::optional<boost::asio::ip::udp::endpoint>> _clients;
```

Par :
```cpp
// ✅ APRÈS
struct ClientInfo {
    boost::asio::ip::udp::endpoint endpoint;
    uint32_t playerId;
    uint32_t lastSequence;
    std::chrono::steady_clock::time_point lastSeen;
    bool connected;
};

std::map<boost::asio::ip::udp::endpoint, ClientInfo> _connectedClients;
uint32_t _nextPlayerId = 1;
```

### Étape 2 : Modifier `ServerRoom.cpp` - Fonction `process_packet()`

Au début de la fonction, ajouter :
```cpp
void ServerRoom::process_packet(std::vector<u_int8_t> data, endpoint client_ep) {
    // ✅ Enregistrer ou mettre à jour le client
    if (_connectedClients.find(client_ep) == _connectedClients.end()) {
        ClientInfo newClient;
        newClient.endpoint = client_ep;
        newClient.playerId = _nextPlayerId++;
        newClient.lastSequence = 0;
        newClient.lastSeen = std::chrono::steady_clock::now();
        newClient.connected = true;
        
        _connectedClients[client_ep] = newClient;
        std::cout << "[SERVER ROOM] New client connected: " << client_ep 
                 << " (playerId=" << newClient.playerId << ")" << std::endl;
        std::cout << "[SERVER ROOM] Total clients: " << _connectedClients.size() << std::endl;
    } else {
        // Mettre à jour lastSeen
        _connectedClients[client_ep].lastSeen = std::chrono::steady_clock::now();
    }
    
    // Reste du code existant...
    std::cout << "[SERVER ROOM]: Read Packet." << std::endl;
```

### Étape 3 : Modifier `ServerRoom.cpp` - Fonction `Tx()`

Remplacer toute la fonction par :
```cpp
void ServerRoom::Tx() {
    auto packets = _instance_game->getData();
    
    // ✅ Nettoyer les clients inactifs (timeout 10 secondes)
    auto now = std::chrono::steady_clock::now();
    for (auto it = _connectedClients.begin(); it != _connectedClients.end(); ) {
        auto timeSinceLastSeen = std::chrono::duration_cast<std::chrono::seconds>(
            now - it->second.lastSeen
        ).count();
        
        if (timeSinceLastSeen > 10) {
            std::cout << "[SERVER ROOM] Client timeout: " << it->first << std::endl;
            it = _connectedClients.erase(it);
        } else {
            ++it;
        }
    }
    
    // ✅ Envoyer à TOUS les clients connectés
    for (auto& [endpoint, clientInfo] : _connectedClients) {
        for (auto &packet : packets) {
            if (!packet) continue;
            
            std::vector<uint8_t> entityData = _manager.buildPacket(*packet);
            
            _socket.async_send_to(
                boost::asio::buffer(entityData),
                endpoint,  // ✅ Chaque client reçoit le packet
                boost::asio::bind_executor(
                    _strand,
                    [this, endpoint](boost::system::error_code errc, std::size_t bytes_send) {
                        if (errc) {
                            std::cerr << "[SERVER ROOM] Tx error to " << endpoint 
                                     << ": " << errc.message() << std::endl;
                        }
                    }
                )
            );
        }
    }
    
    // Nettoyer les packets
    for (auto packet : packets) {
        delete packet;
    }
}
```

### Étape 4 : Supprimer les anciennes fonctions (optionnel)

Dans `ServerRoom.hpp`, supprimer si elles existent :
```cpp
// ❌ SUPPRIMER
void AddClient(boost::asio::ip::udp::endpoint ep_client);
void RemoveSpecificClient(std::size_t idx);
void RemoveAllClient();
```

Dans `ServerRoom.cpp`, supprimer les implémentations correspondantes.

**Test multi-clients :**
```bash
# Terminal 1 : Serveur
./r-type_server

# Terminal 2 : Client 1
./r-type_client

# Terminal 3 : Client 2
./r-type_client

# Terminal 4 : Client 3
./r-type_client

# Vérifier logs serveur : doit afficher "Total clients: N"
```

---

## 3. 📊 Ajouter Ping/Pong (45 minutes)

### Étape 1 : Modifier `RType-Game/Packets/IPacket.hpp`

Ajouter dans l'enum :
```cpp
enum class PacketType : uint8_t {
    // ... existant ...
    PING = 0x20,
    PONG = 0x21,
    // ... reste
};
```

### Étape 2 : Créer `RType-Game/Packets/PingPacket.hpp`

```cpp
#ifndef PINGPACKET_HPP_
#define PINGPACKET_HPP_

#include "IPacket.hpp"
#include <chrono>
#include <cstring>

class PingPacket : public IPacket {
public:
    uint32_t sequence;
    uint64_t clientTimestamp;
    
    PingPacket() : sequence(0), clientTimestamp(0) {}
    
    PacketType getType() const override { return PacketType::PING; }
    
    std::vector<uint8_t> serialize() const override {
        std::vector<uint8_t> data(sizeof(sequence) + sizeof(clientTimestamp));
        std::memcpy(data.data(), &sequence, sizeof(sequence));
        std::memcpy(data.data() + sizeof(sequence), &clientTimestamp, sizeof(clientTimestamp));
        return data;
    }
    
    void deserialize(const std::vector<uint8_t>& data) override {
        if (data.size() < sizeof(sequence) + sizeof(clientTimestamp))
            throw std::runtime_error("Invalid PingPacket size");
        std::memcpy(&sequence, data.data(), sizeof(sequence));
        std::memcpy(&clientTimestamp, data.data() + sizeof(sequence), sizeof(clientTimestamp));
    }
};

class PongPacket : public IPacket {
public:
    uint32_t sequence;
    uint64_t clientTimestamp;
    uint64_t serverTimestamp;
    
    PongPacket() : sequence(0), clientTimestamp(0), serverTimestamp(0) {}
    
    PacketType getType() const override { return PacketType::PONG; }
    
    std::vector<uint8_t> serialize() const override {
        std::vector<uint8_t> data(sizeof(sequence) + sizeof(clientTimestamp) + sizeof(serverTimestamp));
        size_t offset = 0;
        std::memcpy(data.data() + offset, &sequence, sizeof(sequence));
        offset += sizeof(sequence);
        std::memcpy(data.data() + offset, &clientTimestamp, sizeof(clientTimestamp));
        offset += sizeof(clientTimestamp);
        std::memcpy(data.data() + offset, &serverTimestamp, sizeof(serverTimestamp));
        return data;
    }
    
    void deserialize(const std::vector<uint8_t>& data) override {
        if (data.size() < sizeof(sequence) + sizeof(clientTimestamp) + sizeof(serverTimestamp))
            throw std::runtime_error("Invalid PongPacket size");
        size_t offset = 0;
        std::memcpy(&sequence, data.data() + offset, sizeof(sequence));
        offset += sizeof(sequence);
        std::memcpy(&clientTimestamp, data.data() + offset, sizeof(clientTimestamp));
        offset += sizeof(clientTimestamp);
        std::memcpy(&serverTimestamp, data.data() + offset, sizeof(serverTimestamp));
    }
};

#endif
```

### Étape 3 : Modifier `Networking/PacketsManager.cpp`

Ajouter include :
```cpp
#include "../RType-Game/Packets/PingPacket.hpp"
```

Dans le constructeur :
```cpp
PacketsManager::PacketsManager()
{
    _factory.registerPacket<LoginPacket>();
    _factory.registerPacket<RoomPacket>();
    _factory.registerPacket<GameStatePacket>();
    _factory.registerPacket<InputPacket>();
    _factory.registerPacket<PingPacket>();    // ✅ AJOUTER
    _factory.registerPacket<PongPacket>();    // ✅ AJOUTER
}
```

### Étape 4 : Modifier `Networking/client/ClientRoom.hpp`

Ajouter membres :
```cpp
class ClientRoom {
private:
    uint32_t _pingSequence = 0;
    std::deque<uint32_t> _rttHistory;
    boost::asio::steady_timer _pingTimer;
    
public:
    float getAveragePing() const;  // Déclaration
    void sendPing();               // Déclaration
    void onPongReceived(PongPacket pong);  // Déclaration
```

### Étape 5 : Modifier `Networking/client/ClientRoom.cpp`

Ajouter include :
```cpp
#include "../RType-Game/Packets/PingPacket.hpp"
```

Modifier le constructeur pour initialiser le timer :
```cpp
ClientRoom::ClientRoom(...) :
    // ... existant ...
    _send_timer(io_context),
    _pingTimer(io_context)  // ✅ AJOUTER
{
    // ... code existant ...
    
    // ✅ Démarrer la boucle de ping
    _pingTimer.expires_after(std::chrono::milliseconds(500));
    _pingTimer.async_wait([this](boost::system::error_code ec) {
        if (!ec) {
            sendPing();
        }
    });
}
```

Ajouter les implémentations à la fin du fichier :
```cpp
void ClientRoom::sendPing() {
    PingPacket ping;
    ping.sequence = _pingSequence++;
    ping.clientTimestamp = std::chrono::duration_cast<std::chrono::microseconds>(
        std::chrono::steady_clock::now().time_since_epoch()
    ).count();
    
    auto data = _manager.buildPacket(ping);
    boost::system::error_code ec;
    _socket.send_to(boost::asio::buffer(data), _server_endpoint, 0, ec);
    
    if (ec) {
        std::cerr << "[CLIENT] Ping send error: " << ec.message() << std::endl;
    }
    
    // Programmer le prochain ping dans 500ms
    _pingTimer.expires_after(std::chrono::milliseconds(500));
    _pingTimer.async_wait([this](boost::system::error_code ec) {
        if (!ec) sendPing();
    });
}

void ClientRoom::onPongReceived(PongPacket pong) {
    auto now = std::chrono::duration_cast<std::chrono::microseconds>(
        std::chrono::steady_clock::now().time_since_epoch()
    ).count();
    
    uint32_t rtt = now - pong.clientTimestamp;
    _rttHistory.push_back(rtt);
    
    if (_rttHistory.size() > 100) {
        _rttHistory.pop_front();
    }
    
    std::cout << "[CLIENT] RTT: " << (rtt / 1000.0f) << "ms" << std::endl;
}

float ClientRoom::getAveragePing() const {
    if (_rttHistory.empty()) return 0.0f;
    
    uint64_t sum = std::accumulate(_rttHistory.begin(), _rttHistory.end(), 0ULL);
    return (sum / _rttHistory.size()) / 1000.0f;  // ms
}
```

Modifier `start_receive()` pour gérer les PONGs :
```cpp
void ClientRoom::start_receive() {
    auto recv_endpoint = std::make_shared<boost::asio::ip::udp::endpoint>();
    _socket.async_receive_from(
        boost::asio::buffer(_recv_buffer), *recv_endpoint,
        [this, recv_endpoint](std::error_code ec, std::size_t bytes_recvd) {
            if (!ec && bytes_recvd > 0) {
                auto packets = _manager.parsePacket(_recv_buffer);
                if (!packets) {
                    std::cout << "[CLIENT ROOM]: Invalid packet." << std::endl;
                } else if (packets->getType() == PacketType::GAME_STATE) {
                    auto game_state_raw = dynamic_cast<GameStatePacket *>(packets.get());
                    if (game_state_raw) {
                        auto game_state_copy = new GameStatePacket(*game_state_raw);
                        _instance_game->setData({game_state_copy});
                    }
                } else if (packets->getType() == PacketType::PONG) {  // ✅ AJOUTER
                    auto pong = dynamic_cast<PongPacket *>(packets.get());
                    if (pong) {
                        onPongReceived(*pong);
                    }
                }
            }
            start_receive();
        });
}
```

### Étape 6 : Modifier `Networking/server/ServerRoom.cpp`

Ajouter include :
```cpp
#include "../../RType-Game/Packets/PingPacket.hpp"
```

Modifier `process_packet()` :
```cpp
void ServerRoom::process_packet(std::vector<u_int8_t> data, endpoint client_ep) {
    // ... code existant ...
    
    auto packets = _manager.parsePacket(data);
    if (!packets) {
        std::cerr << "[SERVER ROOM]: Invalid packet." << std::endl;
        return;
    }
    
    // ✅ AJOUTER : Gérer les PINGs
    if (packets->getType() == PacketType::PING) {
        auto ping = dynamic_cast<PingPacket*>(packets.get());
        if (ping) {
            // Créer un PONG
            PongPacket pong;
            pong.sequence = ping->sequence;
            pong.clientTimestamp = ping->clientTimestamp;
            pong.serverTimestamp = std::chrono::duration_cast<std::chrono::microseconds>(
                std::chrono::steady_clock::now().time_since_epoch()
            ).count();
            
            // Renvoyer immédiatement
            auto data = _manager.buildPacket(pong);
            boost::system::error_code ec;
            _socket.send_to(boost::asio::buffer(data), client_ep, 0, ec);
            
            if (!ec) {
                std::cout << "[SERVER] Sent PONG seq=" << pong.sequence << std::endl;
            }
        }
        return;
    }
    
    // Reste du code pour INPUT packets...
    if (packets->getType() == PacketType::INPUT) {
        // ... code existant ...
    }
}
```

**Test :**
```bash
# Compiler
cd build && cmake .. && make

# Lancer serveur
./r-type_server

# Lancer client
./r-type_client

# Vérifier logs client : doit afficher "RTT: Xms" toutes les 500ms
```

---

## 4. 📊 Afficher Network Stats (30 minutes)

### Modifier `RType-Game/Packets/RTypeGame.cpp`

Dans la fonction `render()`, ajouter à la fin :
```cpp
void RTypeGame::render() {
    // ... code existant de rendu ...
    
    // ✅ AJOUTER : Afficher les stats réseau
    if (_backend) {
        // FPS
        float fps = (deltaTime > 0) ? 1.0f / deltaTime : 0.0f;
        _backend->drawText(10, 10, "FPS: " + std::to_string((int)fps), {0, 255, 0, 255});
        
        // Note: Pour ping, il faudrait accéder à ClientRoom
        // Pour l'instant, juste un placeholder
        _backend->drawText(10, 30, "Ping: -- ms", {255, 255, 0, 255});
        _backend->drawText(10, 50, "Entities: " + std::to_string(_entities.size()), {255, 255, 255, 255});
    }
}
```

---

## 🧪 Validation complète

### Script de test
```bash
#!/bin/bash

echo "=== Test Track #2 Networking ==="

# 1. Compiler
echo "[1/4] Compilation..."
cd build
cmake .. && make -j4
cd ..

# 2. Lancer serveur en background
echo "[2/4] Lancement serveur..."
./r-type_server &
SERVER_PID=$!
sleep 2

# 3. Lancer 2 clients
echo "[3/4] Lancement clients..."
./r-type_client &
CLIENT1_PID=$!
sleep 1
./r-type_client &
CLIENT2_PID=$!

# 4. Attendre 10 secondes et vérifier
echo "[4/4] Test en cours (10s)..."
sleep 10

# Vérifier les logs
echo ""
echo "=== Vérifications ==="
echo "✓ Serveur doit afficher 'Total clients: 2'"
echo "✓ Clients doivent afficher 'RTT: Xms'"
echo "✓ Serveur doit afficher 'Sending input seq=X'"

# Cleanup
kill $CLIENT1_PID $CLIENT2_PID $SERVER_PID 2>/dev/null

echo ""
echo "✅ Test terminé !"
```

Sauvegarder dans `test_networking.sh` et exécuter :
```bash
chmod +x test_networking.sh
./test_networking.sh
```

---

## ✅ Checklist finale

Après ces 4 fixes, vous devriez avoir :

- [x] ✅ Sequence numbers fonctionnels
- [x] ✅ Détection de packets perdus/dupliqués
- [x] ✅ Multi-clients supporté (2+ joueurs)
- [x] ✅ Mesure de latency (Ping/Pong)
- [x] ✅ Logs détaillés pour debug
- [ ] ⏳ Network stats UI (basique)

**Temps total : ~3 heures**
**Impact : Passage de 20% à 50% de Track #2 complétée !**

---

**Document créé le 28 octobre 2025**
