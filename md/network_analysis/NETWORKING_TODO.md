# 🚀 TODO List - Track #2 Networking

## ⚡ Actions CRITIQUES (à faire cette semaine)

### 1. ⚠️ Implémenter les Sequence Numbers (URGENT)
**Fichiers à modifier :**
- `RType-Game/Packets/RTypeGame.cpp` (ligne 280-281)
- `RType-Game/Packets/InputPacket.hpp`
- `RType-Game/Packets/GameStatePacket.hpp`

**Ce qu'il faut faire :**
```cpp
// Dans RTypeGame.cpp
class RTypeGame {
    uint32_t _inputSequence = 0;  // Ajouter ce membre
    
    void handleInput() {
        inputPkt->playerId = _myPlayerId;  // À implémenter
        inputPkt->sequence = _inputSequence++;  // Incrémenter !
    }
};

// Dans ServerRoom.cpp
void ServerRoom::process_packet(std::vector<u_int8_t> data, endpoint) {
    if (packets->getType() == PacketType::INPUT) {
        auto input = dynamic_cast<InputPacket *>(packets.get());
        
        // ✅ AJOUTER : Vérifier la séquence
        if (input->sequence <= _lastReceivedSequence[endpoint]) {
            std::cerr << "Duplicate or old packet, ignoring" << std::endl;
            return;  // Packet dupliqué ou ancien
        }
        
        // ✅ AJOUTER : Détecter les pertes
        if (input->sequence > _lastReceivedSequence[endpoint] + 1) {
            uint32_t lost = input->sequence - _lastReceivedSequence[endpoint] - 1;
            std::cerr << "Lost " << lost << " packets!" << std::endl;
        }
        
        _lastReceivedSequence[endpoint] = input->sequence;
    }
}
```

**Impact :** Permet de détecter packets perdus, dupliqués, réordonnés.

---

### 2. 🔧 Corriger le système Multi-clients
**Fichier à modifier :** `Networking/server/ServerRoom.cpp`

**Problème actuel :**
```cpp
// ❌ N'utilise qu'UN SEUL endpoint
void ServerRoom::Tx() {
    client.endpoint = _remote_endpoint;  // Un seul client !
}
```

**Solution :**
```cpp
class ServerRoom {
    struct ClientInfo {
        boost::asio::ip::udp::endpoint endpoint;
        uint32_t playerId;
        uint32_t lastSequence;
        std::chrono::steady_clock::time_point lastSeen;
    };
    
    std::map<boost::asio::ip::udp::endpoint, ClientInfo> _clients;
    
    void process_packet(std::vector<u_int8_t> data, endpoint client_ep) {
        // Enregistrer ou mettre à jour le client
        if (_clients.find(client_ep) == _clients.end()) {
            _clients[client_ep] = {client_ep, nextPlayerId++, 0, now()};
            std::cout << "New client connected: " << client_ep << std::endl;
        }
        _clients[client_ep].lastSeen = now();
        
        // Traiter le packet...
    }
    
    void Tx() {
        auto packets = _instance_game->getData();
        
        // ✅ Envoyer à TOUS les clients
        for (auto& [endpoint, clientInfo] : _clients) {
            for (auto& packet : packets) {
                auto data = _manager.buildPacket(*packet);
                _socket.async_send_to(
                    boost::asio::buffer(data),
                    endpoint,  // ✅ Chaque client !
                    [](error_code ec, size_t) {
                        if (ec) std::cerr << "Send error: " << ec.message() << std::endl;
                    }
                );
            }
        }
    }
    
    // ✅ Nettoyer les clients inactifs (timeout)
    void cleanupInactiveClients() {
        auto now = std::chrono::steady_clock::now();
        for (auto it = _clients.begin(); it != _clients.end(); ) {
            if (now - it->second.lastSeen > std::chrono::seconds(10)) {
                std::cout << "Client timeout: " << it->first << std::endl;
                it = _clients.erase(it);
            } else {
                ++it;
            }
        }
    }
};
```

**Impact :** Support réel du multi-joueurs !

---

### 3. 📊 Ajouter Ping/Pong pour mesurer la latence
**Fichiers à créer :**

**A) `RType-Game/Packets/PingPacket.hpp`**
```cpp
#ifndef PINGPACKET_HPP_
#define PINGPACKET_HPP_

#include "IPacket.hpp"
#include <chrono>

class PingPacket : public IPacket {
public:
    uint32_t sequence;
    uint64_t clientTimestamp;  // microseconds depuis epoch
    
    PingPacket() : sequence(0), clientTimestamp(0) {}
    
    PacketType getType() const override { return PacketType::PING; }
    
    std::vector<uint8_t> serialize() const override {
        std::vector<uint8_t> data(sizeof(sequence) + sizeof(clientTimestamp));
        std::memcpy(data.data(), &sequence, sizeof(sequence));
        std::memcpy(data.data() + sizeof(sequence), &clientTimestamp, sizeof(clientTimestamp));
        return data;
    }
    
    void deserialize(const std::vector<uint8_t>& data) override {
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

**B) Modifier `IPacket.hpp`**
```cpp
enum class PacketType : uint8_t {
    // ... existant ...
    PING = 0x20,
    PONG = 0x21,
};
```

**C) Ajouter dans `ClientRoom.hpp`**
```cpp
class ClientRoom {
    uint32_t _pingSequence = 0;
    std::deque<uint32_t> _rttHistory;
    boost::asio::steady_timer _pingTimer;
    
    void startPingLoop() {
        // Envoyer un ping toutes les 500ms
        _pingTimer.expires_after(std::chrono::milliseconds(500));
        _pingTimer.async_wait([this](error_code ec) {
            if (!ec) {
                sendPing();
                startPingLoop();
            }
        });
    }
    
    void sendPing() {
        PingPacket ping;
        ping.sequence = _pingSequence++;
        ping.clientTimestamp = std::chrono::duration_cast<std::chrono::microseconds>(
            std::chrono::steady_clock::now().time_since_epoch()
        ).count();
        
        auto data = _manager.buildPacket(ping);
        _socket.send_to(boost::asio::buffer(data), _server_endpoint);
    }
    
    void onPongReceived(PongPacket pong) {
        auto now = std::chrono::duration_cast<std::chrono::microseconds>(
            std::chrono::steady_clock::now().time_since_epoch()
        ).count();
        
        uint32_t rtt = now - pong.clientTimestamp;  // microseconds
        _rttHistory.push_back(rtt);
        
        if (_rttHistory.size() > 100) {
            _rttHistory.pop_front();
        }
        
        std::cout << "RTT: " << (rtt / 1000.0f) << "ms" << std::endl;
    }
    
    float getAveragePing() const {
        if (_rttHistory.empty()) return 0.0f;
        uint64_t sum = std::accumulate(_rttHistory.begin(), _rttHistory.end(), 0ULL);
        return (sum / _rttHistory.size()) / 1000.0f;  // ms
    }
};
```

**D) Serveur répond aux pings (`ServerRoom.cpp`)**
```cpp
void ServerRoom::process_packet(std::vector<u_int8_t> data, endpoint client_ep) {
    auto packets = _manager.parsePacket(data);
    
    if (packets->getType() == PacketType::PING) {
        auto ping = dynamic_cast<PingPacket*>(packets.get());
        
        // Créer un pong
        PongPacket pong;
        pong.sequence = ping->sequence;
        pong.clientTimestamp = ping->clientTimestamp;
        pong.serverTimestamp = std::chrono::duration_cast<std::chrono::microseconds>(
            std::chrono::steady_clock::now().time_since_epoch()
        ).count();
        
        // Renvoyer immédiatement
        auto data = _manager.buildPacket(pong);
        _socket.send_to(boost::asio::buffer(data), client_ep);
    }
}
```

**Impact :** Mesure de latency en temps réel !

---

## 📈 Actions IMPORTANTES (semaine prochaine)

### 4. 📦 Optimiser EntitySnapshot (Data Packing)
**Fichier :** `RType-Game/Packets/GameStatePacket.hpp`

**Avant (21 bytes):**
```cpp
struct EntitySnapshot {
    uint32_t entityId;  // 4 bytes
    uint8_t type;       // 1 byte
    float x, y;         // 8 bytes
    float rotation;     // 4 bytes
    int health;         // 4 bytes
};
```

**Après (10 bytes):**
```cpp
struct EntitySnapshot {
    uint16_t entityId;        // 2 bytes (0-65535)
    uint8_t typeAndHealth;    // 3 bits type + 5 bits health
    uint16_t x_quantized;     // 2 bytes (résolution 0.1)
    uint16_t y_quantized;     // 2 bytes
    uint8_t rotation_byte;    // 1 byte (1.4° precision)
    uint8_t padding;          // 1 byte
    
    // Helper methods
    void setPosition(float x, float y) {
        x_quantized = static_cast<uint16_t>(x * 10.0f);  // 0.1 resolution
        y_quantized = static_cast<uint16_t>(y * 10.0f);
    }
    
    float getX() const { return x_quantized / 10.0f; }
    float getY() const { return y_quantized / 10.0f; }
    
    void setHealth(uint8_t hp) {
        typeAndHealth = (typeAndHealth & 0xE0) | (hp & 0x1F);
    }
    
    uint8_t getHealth() const { return typeAndHealth & 0x1F; }
    
    void setType(uint8_t t) {
        typeAndHealth = (typeAndHealth & 0x1F) | ((t & 0x07) << 5);
    }
    
    uint8_t getType() const { return (typeAndHealth >> 5) & 0x07; }
};
```

**Impact :** Économie de 52% sur la taille des packets !
- 20 entités : 420 bytes → 200 bytes
- À 60 Hz : 25 KB/s → 12 KB/s par client

---

### 5. 🎯 Client-Side Prediction basique

**Créer :** `GameEngine/Networking/PredictionSystem.hpp`

```cpp
#ifndef PREDICTIONSYSTEM_HPP_
#define PREDICTIONSYSTEM_HPP_

#include <deque>
#include <chrono>
#include "../Physics/Components/Position.hpp"
#include "../Physics/Components/Velocity.hpp"

struct PredictedInput {
    uint32_t sequence;
    bool moveUp, moveDown, moveLeft, moveRight;
    Position resultPosition;
    std::chrono::steady_clock::time_point timestamp;
};

class PredictionSystem {
public:
    void predictMovement(uint32_t sequence, bool up, bool down, bool left, bool right, 
                         Position currentPos, Velocity vel, float deltaTime) {
        // Appliquer l'input immédiatement
        Position predicted = currentPos;
        
        if (up) predicted.y -= vel.y * deltaTime;
        if (down) predicted.y += vel.y * deltaTime;
        if (left) predicted.x -= vel.x * deltaTime;
        if (right) predicted.x += vel.x * deltaTime;
        
        // Sauvegarder dans l'historique
        _history.push_back({sequence, up, down, left, right, predicted, 
                           std::chrono::steady_clock::now()});
        
        // Garder 1 seconde d'historique max
        if (_history.size() > 60) {
            _history.pop_front();
        }
        
        // Retourner la position prédite (à appliquer localement)
        return predicted;
    }
    
    Position reconcileWithServer(uint32_t serverAckSequence, Position serverPos) {
        // Trouver l'input correspondant
        auto it = std::find_if(_history.begin(), _history.end(),
            [serverAckSequence](const PredictedInput& p) { 
                return p.sequence == serverAckSequence; 
            });
        
        if (it == _history.end()) {
            // Pas trouvé, accepter la position serveur
            return serverPos;
        }
        
        // Calculer l'erreur
        float errorX = std::abs(it->resultPosition.x - serverPos.x);
        float errorY = std::abs(it->resultPosition.y - serverPos.y);
        float totalError = std::sqrt(errorX * errorX + errorY * errorY);
        
        if (totalError < 5.0f) {
            // Erreur acceptable, garder la prédiction
            return it->resultPosition;
        }
        
        // Erreur trop grande : correction
        std::cout << "Prediction error: " << totalError << ", correcting..." << std::endl;
        
        // Re-simuler tous les inputs après
        Position corrected = serverPos;
        for (auto next = it + 1; next != _history.end(); ++next) {
            // Re-appliquer l'input
            if (next->moveUp) corrected.y -= 5.0f;  // velocity * deltaTime
            if (next->moveDown) corrected.y += 5.0f;
            if (next->moveLeft) corrected.x -= 5.0f;
            if (next->moveRight) corrected.x += 5.0f;
        }
        
        return corrected;
    }
    
private:
    std::deque<PredictedInput> _history;
};

#endif
```

**Utilisation dans `RTypeGame.cpp`:**
```cpp
class RTypeGame {
    PredictionSystem _prediction;
    
    void handleInput() {
        // Créer l'input packet
        InputPacket* input = new InputPacket();
        input->sequence = _inputSequence++;
        input->moveUp = _backend->isKeyPressed("Up");
        // ... autres inputs
        
        // ✅ Prédire immédiatement (pas d'attente serveur)
        auto predictedPos = _prediction.predictMovement(
            input->sequence,
            input->moveUp, input->moveDown, input->moveLeft, input->moveRight,
            _playerPosition,
            _playerVelocity,
            deltaTime
        );
        
        // Appliquer la prédiction localement
        _playerPosition = predictedPos;
        
        // Envoyer au serveur
        _outputData.push_back(input);
    }
    
    void onServerUpdate(GameStatePacket* state) {
        // Trouver le joueur dans l'état serveur
        auto playerSnapshot = findPlayerEntity(state->entities);
        
        // ✅ Réconcilier avec la prédiction
        _playerPosition = _prediction.reconcileWithServer(
            state->frame,  // Ou utiliser le lastAck si disponible
            {playerSnapshot.x, playerSnapshot.y}
        );
    }
};
```

**Impact :** Input lag fortement réduit ! Le joueur voit son action immédiatement.

---

## 📊 Network Metrics (Debug UI)

**Créer :** `GameEngine/Networking/NetworkStats.hpp`

```cpp
class NetworkStats {
public:
    uint32_t frameCount = 0;
    uint32_t packetsSent = 0;
    uint32_t packetsReceived = 0;
    uint32_t bytesSent = 0;
    uint32_t bytesReceived = 0;
    float currentFPS = 0.0f;
    float averagePing = 0.0f;
    float packetLoss = 0.0f;
    
    void render(graphics::IGraphicsBackend* backend) {
        // Position en haut à droite
        int x = 10, y = 10;
        
        backend->drawText(x, y, "=== Network Stats ===", {255, 255, 255, 255});
        y += 20;
        
        backend->drawText(x, y, "FPS: " + std::to_string((int)currentFPS), {0, 255, 0, 255});
        y += 20;
        
        // Ping avec couleur selon la valeur
        auto pingColor = averagePing < 50 ? Color{0, 255, 0, 255} :    // Vert
                        averagePing < 100 ? Color{255, 255, 0, 255} :   // Jaune
                                           Color{255, 0, 0, 255};        // Rouge
        backend->drawText(x, y, "Ping: " + std::to_string((int)averagePing) + "ms", pingColor);
        y += 20;
        
        backend->drawText(x, y, "Loss: " + std::to_string(packetLoss * 100) + "%", 
                         packetLoss > 0.05f ? Color{255, 0, 0, 255} : Color{255, 255, 255, 255});
        y += 20;
        
        backend->drawText(x, y, "Down: " + formatBandwidth(bytesReceived), {255, 255, 255, 255});
        y += 20;
        
        backend->drawText(x, y, "Up: " + formatBandwidth(bytesSent), {255, 255, 255, 255});
    }
    
private:
    std::string formatBandwidth(uint32_t bytes) {
        if (bytes < 1024) return std::to_string(bytes) + " B/s";
        if (bytes < 1024 * 1024) return std::to_string(bytes / 1024) + " KB/s";
        return std::to_string(bytes / (1024 * 1024)) + " MB/s";
    }
};
```

**Intégration dans `RTypeGame::render()`:**
```cpp
void RTypeGame::render() {
    // ... rendu normal ...
    
    // Afficher les stats réseau
    _networkStats.currentFPS = 1.0f / deltaTime;
    _networkStats.averagePing = _clientRoom->getAveragePing();
    _networkStats.render(_backend);
}
```

---

## 📅 Planning

### Cette semaine (28 oct - 3 nov)
- [x] Analyse du code existant
- [ ] Implémenter sequence numbers
- [ ] Corriger multi-clients
- [ ] Ajouter Ping/Pong

### Semaine prochaine (4-10 nov)
- [ ] Optimiser EntitySnapshot
- [ ] Client-side prediction basique
- [ ] Network metrics UI
- [ ] Tests avec latency simulée

### Dans 2 semaines (11-17 nov)
- [ ] Delta compression
- [ ] Entity interpolation
- [ ] Système ACK/NACK
- [ ] Documentation

---

## 🧪 Comment tester

### Simuler du lag
```bash
# Linux - ajouter 100ms de latency sur localhost
sudo tc qdisc add dev lo root netem delay 100ms

# Ajouter packet loss 5%
sudo tc qdisc change dev lo root netem delay 100ms loss 5%

# Reset
sudo tc qdisc del dev lo root
```

### Tester multi-clients
```bash
# Terminal 1 : Serveur
./r-type_server

# Terminal 2 : Client 1
./r-type_client

# Terminal 3 : Client 2
./r-type_client
```

---

## 📚 Références

- [Fast-Paced Multiplayer](https://www.gabrielgambetta.com/client-server-game-architecture.html)
- [Gaffer On Games](https://gafferongames.com/post/what_every_programmer_needs_to_know_about_game_networking/)
- [Valve Source Multiplayer Networking](https://developer.valvesoftware.com/wiki/Source_Multiplayer_Networking)

---

**Dernière mise à jour : 28 octobre 2025**
