# 📦 Système de Packets R-Type

## 🎯 C'est quoi un Packet ?

Un **packet** est une **structure de données** qu'on envoie sur le réseau. C'est comme une lettre :

- **Type** : Pour savoir ce qu'elle contient (login, input, état du jeu...)
- **Données** : Le contenu (nom du joueur, position, etc.)
- **Format binaire** : Pour l'envoi sur le réseau (bytes)

## 📂 Structure

```
RType-Game/Packets
├── IPacket.hpp              # Interface de base
├── LoginPacket.hpp          # Connexion d'un joueur
├── InputPacket.hpp          # Inputs du joueur (clavier)
├── GameStatePacket.hpp      # État complet du jeu
├── example_usage.cpp        # Exemple d'utilisation
└── README.md                # Ce fichier
```

## 🔄 Flux de communication

```
┌─────────────────────────────────────────────────────────────┐
│                     COMMUNICATION                            │
└─────────────────────────────────────────────────────────────┘

CLIENT                          SERVEUR
  │                                │
  │  1. LOGIN PACKET               │
  ├───────────────────────────────►│
  │  "Alice"                       │
  │                                │
  │                                │  2. Accepte la connexion
  │                                │     Crée l'entité joueur
  │                                │
  │  3. INPUT PACKET (60 Hz)       │
  ├───────────────────────────────►│
  │  {up:true, shoot:true}         │
  │                                │
  │                                │  4. Update la physique
  │                                │     Spawn ennemis
  │                                │     Calcule collisions
  │                                │
  │  5. GAME STATE PACKET (60 Hz)  │
  │◄───────────────────────────────┤
  │  {entities, score, gameOver}   │
  │                                │
  │  6. Affiche l'état reçu        │
  │     (render)                   │
  │                                │
```

## 📋 Types de Packets

### 1️⃣ LoginPacket (Client → Serveur)

**Usage** : Se connecter au serveur

```cpp
LoginPacket packet("Alice");
std::vector<uint8_t> bytes = packet.serialize();
socket.send(bytes);
```

**Format binaire** :
```
[2 bytes: longueur] [N bytes: nom]
0x05 0x00 'A' 'l' 'i' 'c' 'e'
```

---

### 2️⃣ InputPacket (Client → Serveur)

**Usage** : Envoyer les touches pressées (60 fois/seconde)

```cpp
InputPacket packet;
packet.playerId = 42;
packet.moveUp = true;
packet.shoot = true;
packet.sequence = 100;

std::vector<uint8_t> bytes = packet.serialize();
socket.send(bytes);
```

**Format binaire** :
```
[4 bytes: playerId] [1 byte: bitfield] [4 bytes: sequence]
0x2A 0x00 0x00 0x00  0x11  0x64 0x00 0x00 0x00
     42              ↑      100
                     └─ bit 0 (up) + bit 4 (shoot) = 0x11
```

**Bitfield des touches** :
- Bit 0 : moveUp
- Bit 1 : moveDown
- Bit 2 : moveLeft
- Bit 3 : moveRight
- Bit 4 : shoot

---

### 3️⃣ GameStatePacket (Serveur → Client)

**Usage** : Envoyer l'état complet du jeu (60 fois/seconde)

```cpp
GameStatePacket packet;
packet.frame = 1000;
packet.score = 5000;

EntitySnapshot player;
player.entityId = 1;
player.type = 0;  // Player
player.x = 100.0f;
player.y = 200.0f;
player.health = 3;
packet.entities.push_back(player);

std::vector<uint8_t> bytes = packet.serialize();
socket.send(bytes);
```

**Format binaire** :
```
[4: frame] [4: nb_entities] [EntitySnapshots...] [4: score] [1: gameOver]
```

---

## 🔧 Comment utiliser

### **Sur le CLIENT**

```cpp
#include "Networking/Packets/LoginPacket.hpp"
#include "Networking/Packets/InputPacket.hpp"
#include "Networking/Packets/GameStatePacket.hpp"

// 1. Connexion
LoginPacket loginPkt("Alice");
client.send(loginPkt.serialize());

// 2. Boucle de jeu (60 Hz)
while (running) {
    // Capturer les inputs
    InputPacket inputPkt;
    inputPkt.playerId = myId;
    inputPkt.moveUp = keyboard.isPressed(Key::Up);
    inputPkt.shoot = keyboard.isPressed(Key::Space);
    inputPkt.sequence = frameCount++;
    
    // Envoyer au serveur
    client.send(inputPkt.serialize());
    
    // Recevoir l'état du jeu
    std::vector<uint8_t> data = client.receive();
    GameStatePacket statePkt;
    statePkt.deserialize(data);
    
    // Mettre à jour le rendu
    for (auto& entity : statePkt.entities) {
        updateEntity(entity);
    }
    
    render();
}
```

### **Sur le SERVEUR**

```cpp
#include "Networking/Packets/LoginPacket.hpp"
#include "Networking/Packets/InputPacket.hpp"
#include "Networking/Packets/GameStatePacket.hpp"

// Map des joueurs connectés
std::unordered_map<endpoint, uint32_t> players;

// Boucle serveur
while (running) {
    // 1. Recevoir les inputs des clients
    auto [data, endpoint] = server.receive();
    
    InputPacket inputPkt;
    inputPkt.deserialize(data);
    
    // 2. Appliquer les inputs
    applyInputs(players[endpoint], inputPkt);
    
    // 3. Mettre à jour la physique
    physicsSystem.update(registry, deltaTime);
    collisionSystem.update(registry);
    
    // 4. Créer le packet d'état
    GameStatePacket statePkt;
    statePkt.frame = currentFrame++;
    statePkt.score = calculateScore();
    
    // Ajouter toutes les entités
    for (auto entity : registry.entities()) {
        EntitySnapshot snapshot;
        snapshot.entityId = entity;
        snapshot.x = getPosition(entity).x;
        snapshot.y = getPosition(entity).y;
        snapshot.health = getHealth(entity);
        statePkt.entities.push_back(snapshot);
    }
    
    // 5. Envoyer à tous les clients
    auto bytes = statePkt.serialize();
    for (auto& [ep, _] : players) {
        server.send(bytes, ep);
    }
}
```

---

## 🎓 Concepts clés

### **Sérialisation**
Convertir une structure C++ en bytes pour l'envoi réseau.

```cpp
LoginPacket packet("Alice");
std::vector<uint8_t> bytes = packet.serialize();
// bytes = [0x05, 0x00, 'A', 'l', 'i', 'c', 'e']
```

### **Désérialisation**
Reconstruire une structure C++ depuis des bytes reçus.

```cpp
std::vector<uint8_t> bytes = socket.receive();
LoginPacket packet;
packet.deserialize(bytes);
// packet.username = "Alice"
```

### **Pourquoi utiliser des bytes ?**

Le réseau ne comprend que des **bytes** (0-255). On ne peut pas envoyer directement un `std::string` ou un `float`. Il faut les convertir en bytes.

```cpp
// ❌ Impossible
socket.send(myString);

// ✅ Correct
std::vector<uint8_t> bytes = packet.serialize();
socket.send(bytes);
```

---

## 📊 Taille des packets

| Packet | Taille (bytes) | Fréquence |
|--------|----------------|-----------|
| LoginPacket | 2 + nom | 1 fois |
| InputPacket | 9 | 60 Hz |
| GameStatePacket | ~13 + (25 * nb_entités) | 60 Hz |

**Exemple** : État avec 20 entités = 13 + (25 × 20) = **513 bytes**

À 60 Hz : **513 × 60 = 30 KB/s** par client

---

## 🚀 Pour aller plus loin

### **Compression**

Utilisez la compression LZ4 pour réduire la taille :

```cpp
auto bytes = packet.serialize();
auto compressed = compress_lz4(bytes);  // ~3x plus petit
auto encrypted = xor_crypt(compressed);
socket.send(encrypted);
```

### **Delta Compression**

N'envoyez que ce qui a changé entre deux frames :

```cpp
// Au lieu d'envoyer toutes les entités
GameStatePacket full_state;

// Envoyez seulement les changements
DeltaPacket delta;
delta.updated_entities = getUpdatedEntities();
delta.destroyed_entities = getDestroyedEntities();
```

---

## ✅ Checklist d'utilisation

- [ ] Créer les packets nécessaires (Login, Input, GameState)
- [ ] Implémenter serialize() et deserialize()
- [ ] Tester avec example_usage.cpp
- [ ] Intégrer dans le client (envoi inputs)
- [ ] Intégrer dans le serveur (envoi état)
- [ ] Ajouter compression/chiffrement
- [ ] Gérer les erreurs réseau (packets perdus)

---

## 🐛 Debugging

Pour afficher un packet en hexa :

```cpp
void printBytes(const std::vector<uint8_t>& data) {
    for (auto byte : data) {
        std::cout << std::hex << "0x" << (int)byte << " ";
    }
    std::cout << std::dec << std::endl;
}
```

---

## 📚 Ressources

- [Protocol Buffers (alternative)](https://developers.google.com/protocol-buffers)
- [Gaffer On Games - Serialization](https://gafferongames.com/post/serialization_strategies/)
- [Boost.Asio Documentation](https://www.boost.org/doc/libs/release/doc/html/boost_asio.html)

---

**Créé pour le projet R-Type - Epitech 2025**
