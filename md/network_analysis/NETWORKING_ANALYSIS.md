# 🔍 Analyse Track #2 : Advanced Networking

## 📊 État actuel du projet (Ce qui est fait)

### ✅ Points positifs

#### 1. **Architecture Multi-instance Server** (Partiellement implémenté)
- ✅ System de Room Manager (`RoomManager.cpp`)
- ✅ Gestion de plusieurs instances de jeu en parallèle via `fork()`
- ✅ Chaque room tourne dans un processus séparé
- ✅ Système de lobby basique (ServerHub accepte les connexions)
- ✅ Communication inter-processus via fichiers binaires (`.Room[N].proc`)

#### 2. **Data Transmission Efficiency** (Bien implémenté)
- ✅ **Compression LZ4** : Implémentée dans `compress.cpp`
  - Fonction `compress_lz4()` et `decompress_lz4()`
  - Appliquée automatiquement sur tous les paquets
- ✅ **Chiffrement XOR** : Implémenté dans `encrypt.cpp`
  - Simple mais fonctionnel avec seed 0xAA
- ✅ **Serialization binaire efficace** : Format compact pour les packets
- ✅ **Système de Packets structuré** :
  - IPacket interface
  - LoginPacket, RoomPacket, InputPacket, GameStatePacket
  - PacketsManager pour la gestion centralisée

#### 3. **Architecture réseau de base**
- ✅ Utilisation de Boost.Asio (asynchrone)
- ✅ TCP pour le Hub (lobby)
- ✅ UDP pour les Room (gameplay)
- ✅ Thread pool pour traitement parallèle des packets (ServerRoom)
- ✅ Timer pour envoi périodique (60 Hz)
- ✅ Buffer de 64KB pour les packets UDP

---

## ❌ Ce qui est MAL fait ou INCOMPLET

### 🔴 Problèmes critiques

#### 1. **Absence de fiabilité UDP**
```cpp
// ServerRoom.cpp - Aucune gestion de la fiabilité !
void ServerRoom::Tx() {
    // ❌ Envoie les packets sans ACK
    // ❌ Pas de numéro de séquence vérifié
    // ❌ Pas de détection de perte
    _socket.async_send_to(
        boost::asio::buffer(entityData),
        data.endpoint,
        [this](boost::system::error_code errc, std::size_t bytes_send) {
            // ❌ Erreur ignorée, pas de retry !
            if (errc) {
                std::cout << "[SERVER ROOM]: Tx (" << errc.message() << ")." << std::endl;
            }
        }
    );
}
```

**Conséquences** :
- Packets perdus = entités qui téléportent
- Pas de garantie que les inputs critiques arrivent
- Expérience de jeu catastrophique sur mauvais réseau

#### 2. **Séquence number non utilisé**
```cpp
// RTypeGame.cpp:280-281
inputPkt->playerId = 0;  // TODO: Récupérer le vrai ID du joueur
inputPkt->sequence = 0;  // TODO: Incrémenter le numéro de séquence
```

**Problèmes** :
- Impossible de détecter les packets perdus
- Impossible de détecter les packets dupliqués
- Impossible de réordonner les packets
- Le champ `sequence` dans InputPacket est INUTILISÉ

#### 3. **Pas de mesure de latence**
- ❌ Pas de système PING/PONG
- ❌ Pas de mesure RTT (Round Trip Time)
- ❌ Pas de calcul de jitter
- ❌ Impossible de savoir la qualité de la connexion

#### 4. **Pas de techniques de synchronisation avancées**
- ❌ Pas de client-side prediction
- ❌ Pas de server reconciliation
- ❌ Pas d'interpolation d'entités
- ❌ Pas de lag compensation
- ❌ Inputs directs sans prédiction = input lag visible

#### 5. **Gestion des clients défaillante**
```cpp
// ServerRoom::AddClient - Clients jamais utilisés !
void ServerRoom::AddClient(boost::asio::ip::udp::endpoint ep_client) {
    // ✅ Ajoute le client
    _clients.push_back(ep_client);
}

// ❌ MAIS : dans Tx(), utilise _remote_endpoint au lieu de _clients !
void ServerRoom::Tx() {
    clientPackets client;
    client.endpoint = _remote_endpoint; // ❌ Un seul client supporté !
}
```

**Conséquences** :
- Le système multi-clients ne fonctionne pas vraiment
- Broadcast impossible
- Un seul joueur par room en réalité

#### 6. **Architecture mono-thread bloquante**
```cpp
// Room.cpp
void Room::run() {
    // ❌ io.run() bloque le thread principal
    std::thread io_thread([&io]() { io.run(); });
    
    // ❌ Boucle busy-wait horrible
    while (!lp) {
        usleep(100000); // ❌ 100ms de sleep inutile
    }
}
```

#### 7. **Pas de metrics/profiling**
- ❌ Pas de compteur de FPS
- ❌ Pas de mesure de bandwidth usage
- ❌ Pas de lag meter
- ❌ Impossible de mesurer les performances réseau

---

## 🎯 Ce qu'il FAUT ajouter pour finaliser Track #2

### 📦 Topic 1 : Multi-instance Server (à compléter)

#### ✅ Déjà fait :
- RoomManager avec fork()
- ServerHub pour accepter connexions
- Fichiers .proc pour communication

#### 🔧 À ajouter :

##### 1. **Système de Lobby/Matchmaking complet**
```cpp
// À créer : LobbyManager.hpp
class LobbyManager {
    struct RoomInfo {
        std::size_t roomId;
        std::string gameName;
        std::size_t currentPlayers;
        std::size_t maxPlayers;
        std::string mapName;
        unsigned short port;
    };
    
    // Liste des rooms disponibles
    std::vector<RoomInfo> listRooms();
    
    // Rejoindre une room existante
    std::optional<RoomInfo> joinRoom(std::size_t roomId);
    
    // Créer une nouvelle room
    RoomInfo createRoom(const std::string& gameName, std::size_t maxPlayers);
};
```

##### 2. **Système d'authentification**
```cpp
// À créer : AuthManager.hpp
class AuthManager {
    struct User {
        std::string username;
        std::string passwordHash;  // SHA-256
        uint32_t userId;
        std::time_t lastLogin;
    };
    
    // Enregistrer un nouvel utilisateur
    bool registerUser(const std::string& username, const std::string& password);
    
    // Authentifier
    std::optional<uint32_t> authenticate(const std::string& username, const std::string& password);
    
    // Session management
    std::string createSession(uint32_t userId);
    bool validateSession(const std::string& token);
};
```

##### 3. **Chat système**
```cpp
// À créer : ChatPacket.hpp
class ChatPacket : public IPacket {
public:
    uint32_t senderId;
    std::string message;
    ChatScope scope;  // GLOBAL, ROOM, WHISPER
    
    PacketType getType() const override { return PacketType::CHAT; }
};
```

##### 4. **Scoreboard global**
```cpp
// À créer : ScoreManager.hpp
class ScoreManager {
    struct PlayerStats {
        uint32_t userId;
        std::string username;
        uint32_t gamesPlayed;
        uint32_t wins;
        uint32_t totalScore;
        float averageScore;
    };
    
    void updateScore(uint32_t userId, uint32_t score, bool won);
    std::vector<PlayerStats> getTopPlayers(size_t limit = 10);
};
```

##### 5. **Console d'administration**
```cpp
// À créer : AdminConsole.hpp
class AdminConsole {
    void kickPlayer(uint32_t userId, const std::string& reason);
    void banPlayer(uint32_t userId, std::chrono::hours duration);
    void shutdownRoom(std::size_t roomId);
    void broadcastMessage(const std::string& message);
    void listActivePlayers();
    void getServerStats();
};
```

---

### 📊 Topic 2 : Data Transmission Efficiency (à finaliser)

#### ✅ Déjà fait :
- Compression LZ4
- Chiffrement XOR
- Serialization binaire

#### 🔧 À ajouter :

##### 1. **Data Packing avancé**
```cpp
// À optimiser : GameStatePacket.hpp
struct EntitySnapshot {
    // ❌ Actuel : 4+1+4+4+4+4 = 21 bytes
    uint32_t entityId;  // 4 bytes
    uint8_t type;       // 1 byte
    float x, y;         // 8 bytes
    float rotation;     // 4 bytes
    int health;         // 4 bytes
    
    // ✅ Optimisé : quantization + bit-packing = 10 bytes
    uint16_t entityId;       // 2 bytes (suffisant pour 65k entités)
    uint8_t type : 3;        // 3 bits (8 types max)
    uint8_t health : 5;      // 5 bits (0-31 HP)
    uint16_t x_quantized;    // 2 bytes (0-65535 = résolution de 0.1)
    uint16_t y_quantized;    // 2 bytes
    uint8_t rotation_byte;   // 1 byte (360° / 256 = 1.4° precision)
    
    // Économie : 11 bytes par entité !
    // 20 entités = 220 bytes au lieu de 420 bytes
};
```

##### 2. **Delta Compression**
```cpp
// À créer : DeltaStatePacket.hpp
class DeltaStatePacket : public IPacket {
public:
    uint32_t baseFrame;  // Frame de référence
    
    struct EntityDelta {
        uint16_t entityId;
        uint8_t changedFields;  // Bitfield : x=1, y=2, health=4, etc.
        std::vector<uint8_t> deltaData;  // Seulement les champs modifiés
    };
    
    std::vector<EntityDelta> updates;
    std::vector<uint16_t> destroyed;
    std::vector<EntitySnapshot> spawned;
    
    // Économie : ~70% de réduction si peu de changements
};
```

##### 3. **Message Reliability Layer**
```cpp
// À créer : ReliableUDP.hpp
class ReliableUDP {
    struct ReliableMessage {
        uint32_t sequence;
        uint32_t ack;           // Dernier packet reçu
        uint32_t ackBitfield;   // 32 packets précédents (reçus ou non)
        std::vector<uint8_t> payload;
        std::chrono::steady_clock::time_point sentTime;
    };
    
    std::deque<ReliableMessage> _sendQueue;
    std::map<uint32_t, ReliableMessage> _pendingAcks;
    
    void send(const std::vector<uint8_t>& data, bool reliable = true);
    void onAckReceived(uint32_t ack, uint32_t ackBitfield);
    void retransmitLost();  // Renvoyer les packets non ACK après timeout
};
```

##### 4. **Packet Loss Detection**
```cpp
// À ajouter dans ServerRoom et ClientRoom
class PacketStatistics {
    uint32_t _packetsSent = 0;
    uint32_t _packetsReceived = 0;
    uint32_t _packetsLost = 0;
    uint32_t _packetsDuplicated = 0;
    uint32_t _lastSequence = 0;
    
    void onPacketReceived(uint32_t sequence) {
        _packetsReceived++;
        
        // Détection de perte
        if (sequence > _lastSequence + 1) {
            _packetsLost += (sequence - _lastSequence - 1);
        }
        
        // Détection de duplication
        if (sequence <= _lastSequence) {
            _packetsDuplicated++;
        }
        
        _lastSequence = std::max(_lastSequence, sequence);
    }
    
    float getPacketLossRate() const {
        return (float)_packetsLost / (_packetsReceived + _packetsLost);
    }
};
```

---

### 🎮 Topic 3 : High-level Networking Architecture (CRITIQUE)

#### ❌ Actuellement : RIEN n'est implémenté !

#### 🔧 À implémenter ABSOLUMENT :

##### 1. **Client-Side Prediction**
```cpp
// À créer : PredictionSystem.hpp
class ClientPredictionSystem {
    struct PredictedState {
        uint32_t sequence;
        Position position;
        Velocity velocity;
        std::chrono::steady_clock::time_point timestamp;
    };
    
    std::deque<PredictedState> _history;
    
    // Prédire le mouvement local immédiatement
    void predictMovement(InputPacket input, float deltaTime) {
        // Appliquer l'input localement AVANT la réponse serveur
        auto predictedPos = currentPosition + velocity * deltaTime;
        _history.push_back({input.sequence, predictedPos, velocity, now()});
    }
    
    // Réconcilier avec l'état serveur
    void reconcile(GameStatePacket serverState) {
        // Trouver l'état prédit correspondant
        auto it = std::find_if(_history.begin(), _history.end(),
            [&](const PredictedState& s) { return s.sequence == serverState.lastAck; });
        
        if (it != _history.end()) {
            // Comparer position serveur vs prédite
            float error = distance(it->position, serverState.position);
            
            if (error > THRESHOLD) {
                // Erreur significative : correction
                currentPosition = serverState.position;
                
                // Re-simuler tous les inputs après cette frame
                for (auto next = it + 1; next != _history.end(); ++next) {
                    applyInput(next->input, deltaTime);
                }
            }
        }
    }
};
```

##### 2. **Entity Interpolation**
```cpp
// À créer : InterpolationSystem.hpp
class EntityInterpolationSystem {
    struct EntityState {
        Position position;
        Rotation rotation;
        std::chrono::steady_clock::time_point timestamp;
    };
    
    std::map<uint32_t, std::deque<EntityState>> _stateHistory;
    
    const int INTERPOLATION_DELAY_MS = 100;  // 100ms dans le passé
    
    void onServerUpdate(GameStatePacket state) {
        for (auto& entity : state.entities) {
            _stateHistory[entity.entityId].push_back({
                entity.position,
                entity.rotation,
                now()
            });
        }
    }
    
    Position getInterpolatedPosition(uint32_t entityId) {
        auto& history = _stateHistory[entityId];
        if (history.size() < 2) return history.back().position;
        
        // Interpoler entre deux états
        auto targetTime = now() - ms(INTERPOLATION_DELAY_MS);
        
        // Trouver les deux états encadrants
        auto it = std::lower_bound(history.begin(), history.end(), targetTime);
        if (it == history.begin() || it == history.end()) 
            return history.back().position;
        
        auto& before = *(it - 1);
        auto& after = *it;
        
        // Interpolation linéaire
        float t = (targetTime - before.timestamp) / (after.timestamp - before.timestamp);
        return lerp(before.position, after.position, t);
    }
};
```

##### 3. **Lag Compensation (Server-side)**
```cpp
// À créer : LagCompensationSystem.hpp
class LagCompensationSystem {
    struct WorldSnapshot {
        uint32_t frame;
        std::chrono::steady_clock::time_point timestamp;
        std::map<uint32_t, EntitySnapshot> entities;
    };
    
    std::deque<WorldSnapshot> _history;
    std::map<uint32_t, uint32_t> _clientLatency;  // userId -> latency_ms
    
    void saveSnapshot() {
        WorldSnapshot snapshot;
        snapshot.frame = currentFrame;
        snapshot.timestamp = now();
        // Copier toutes les entités
        _history.push_back(snapshot);
        
        // Garder seulement 1 seconde d'historique
        while (_history.size() > 60) {
            _history.pop_front();
        }
    }
    
    // Rewind du monde pour compenser le lag du joueur
    void rewindForPlayer(uint32_t playerId) {
        auto latency = _clientLatency[playerId];
        auto targetTime = now() - ms(latency);
        
        // Trouver le snapshot correspondant
        auto it = std::lower_bound(_history.begin(), _history.end(), targetTime);
        if (it != _history.end()) {
            // Restaurer les positions au moment où le joueur a tiré
            for (auto& [entityId, snapshot] : it->entities) {
                restoreEntity(entityId, snapshot);
            }
        }
    }
    
    bool checkHit(uint32_t shooterId, Ray ray) {
        rewindForPlayer(shooterId);
        bool hit = performRaycast(ray);
        restoreCurrentState();
        return hit;
    }
};
```

##### 4. **Ping/Latency Measurement**
```cpp
// À créer : PingPacket.hpp
class PingPacket : public IPacket {
public:
    uint32_t sequence;
    uint64_t clientTimestamp;  // microseconds
    PacketType getType() const override { return PacketType::PING; }
};

class PongPacket : public IPacket {
public:
    uint32_t sequence;
    uint64_t clientTimestamp;
    uint64_t serverTimestamp;
    PacketType getType() const override { return PacketType::PONG; }
};

// À ajouter dans ClientRoom
class LatencyMeasurement {
    std::deque<uint32_t> _rttHistory;
    
    void sendPing() {
        PingPacket ping;
        ping.sequence = _pingSequence++;
        ping.clientTimestamp = nowMicros();
        send(ping);
    }
    
    void onPongReceived(PongPacket pong) {
        auto now = nowMicros();
        auto rtt = now - pong.clientTimestamp;
        _rttHistory.push_back(rtt);
        
        // Garder 100 derniers RTT
        if (_rttHistory.size() > 100) {
            _rttHistory.pop_front();
        }
    }
    
    uint32_t getAverageRTT() const {
        return std::accumulate(_rttHistory.begin(), _rttHistory.end(), 0u) / _rttHistory.size();
    }
    
    uint32_t getJitter() const {
        // Écart-type des RTT
        auto mean = getAverageRTT();
        uint64_t variance = 0;
        for (auto rtt : _rttHistory) {
            variance += (rtt - mean) * (rtt - mean);
        }
        return std::sqrt(variance / _rttHistory.size());
    }
};
```

##### 5. **Metrics & Profiling**
```cpp
// À créer : NetworkMetrics.hpp
class NetworkMetrics {
    struct FrameMetrics {
        float fps;
        uint32_t entitiesCount;
        uint32_t packetsReceived;
        uint32_t packetsSent;
        uint32_t bytesReceived;
        uint32_t bytesSent;
        uint32_t latency;
        float packetLoss;
    };
    
    FrameMetrics _current;
    std::deque<FrameMetrics> _history;
    
    void update(float deltaTime) {
        _current.fps = 1.0f / deltaTime;
        _history.push_back(_current);
        _current = {};  // Reset pour la prochaine frame
    }
    
    void render() {
        // Affichage en overlay
        drawText(10, 10, "FPS: " + std::to_string(_current.fps));
        drawText(10, 30, "Ping: " + std::to_string(_current.latency) + "ms");
        drawText(10, 50, "Packet Loss: " + std::to_string(_current.packetLoss * 100) + "%");
        drawText(10, 70, "Down: " + formatBytes(_current.bytesReceived) + "/s");
        drawText(10, 90, "Up: " + formatBytes(_current.bytesSent) + "/s");
        
        // Graph de latency
        drawLatencyGraph(10, 120, _history);
    }
};
```

---

## 📝 Résumé des priorités

### 🔥 Critiques (à faire MAINTENANT)

1. **Système de séquence** : Implémenter correctement les sequence numbers
2. **ACK système** : Fiabilité UDP avec ACK/NACK
3. **Packet loss detection** : Détecter et mesurer les pertes
4. **Client-side prediction** : Réduire l'input lag
5. **Ping/Pong** : Mesurer la latency

### ⚠️ Importantes (à faire après)

6. **Entity interpolation** : Smooth movement
7. **Lag compensation** : Hit registration juste
8. **Delta compression** : Réduire la bande passante
9. **Network metrics** : Debugging et monitoring
10. **Multi-clients broadcast** : Corriger le système actuel

### ✨ Nice-to-have (bonus)

11. **Lobby/Matchmaking** : Interface propre
12. **Auth system** : Gestion utilisateurs
13. **Chat** : Communication joueurs
14. **Scoreboard** : Classement global
15. **Admin console** : Outils d'administration

---

## 📏 Estimation de temps

| Tâche | Temps estimé | Difficulté |
|-------|--------------|------------|
| Sequence numbers + ACK | 2-3 jours | Moyenne |
| Packet loss detection | 1 jour | Facile |
| Client-side prediction | 3-4 jours | Difficile |
| Entity interpolation | 2-3 jours | Moyenne |
| Lag compensation | 4-5 jours | Très difficile |
| Ping/Pong | 1 jour | Facile |
| Delta compression | 2-3 jours | Moyenne |
| Network metrics | 1-2 jours | Facile |
| Multi-clients fix | 1 jour | Facile |
| Lobby system | 2-3 jours | Moyenne |

**Total : ~20-30 jours** (1 mois de travail full-time)

---

## 🎯 Plan d'action recommandé

### Semaine 1 : Fiabilité de base
- [ ] Implémenter sequence numbers
- [ ] Ajouter système ACK/NACK
- [ ] Détection packet loss
- [ ] Mesure latency (Ping/Pong)

### Semaine 2 : Optimisation bande passante
- [ ] Data packing avancé
- [ ] Delta compression
- [ ] Network metrics UI
- [ ] Corriger multi-clients

### Semaine 3 : Architecture avancée
- [ ] Client-side prediction
- [ ] Entity interpolation
- [ ] Server reconciliation

### Semaine 4 : Polish et features
- [ ] Lag compensation
- [ ] Lobby/Matchmaking
- [ ] Auth system
- [ ] Documentation et tests

---

## 📚 Ressources utiles

- [Gaffer On Games - Networking](https://gafferongames.com/categories/game-networking/)
- [Valve - Source Engine Networking](https://developer.valvesoftware.com/wiki/Source_Multiplayer_Networking)
- [Overwatch - Netcode Analysis](https://www.youtube.com/watch?v=W3aieHjyNvw)
- [Fast-Paced Multiplayer (Gabriel Gambetta)](https://www.gabrielgambetta.com/client-server-game-architecture.html)

---

**Document créé le 28 octobre 2025**
