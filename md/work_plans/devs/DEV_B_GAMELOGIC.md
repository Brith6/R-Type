# 🎮 Dev B - Guide d'Implémentation Game Logic Server

**Responsable:** GUI + Game Logic (Refactor Server)  
**Deadline:** Mardi soir (server authoritative) + Mercredi (intégration)  
**Objectif:** Faire tourner la game loop côté serveur sans SFML

---

## 📋 Vue d'ensemble

Tu as LA tâche la plus critique : refactoriser la game logic pour qu'elle tourne server-side **sans dépendre de SFML/Graphics**.

**Problème actuel:** `RTypeGame.cpp` mélange logique de jeu et rendering, impossible à lancer headless sur le serveur.

**Solution:** Créer `GameServer` qui encapsule SEULEMENT la logique (physics, collisions, spawn) et utilise l'ECS.

**Branch Git:** `dev/game-logic-server`

---

## 🎯 TÂCHE 1: Créer GameServer (Mardi matin)

### Fichier: `RType-Game/GameServer.hpp` (NOUVEAU)

**1.1 - Créer la classe GameServer**

```cpp
// RType-Game/GameServer.hpp
#pragma once

#include "Registry/Registry.hpp"
#include "Components/Position.hpp"
#include "Components/Velocity.hpp"
#include "Components/Health.hpp"
#include "Components/Controllable.hpp"
#include "Components/Damage.hpp"
#include "Systems/MovementSystem.hpp"
#include "Systems/CollisionSystem.hpp"
#include "Systems/ShooterSystem.hpp"
#include "Systems/SpawnSystem.hpp"
#include <memory>
#include <chrono>
#include <map>

/**
 * @brief Game logic server - NO GRAPHICS/SFML dependency
 * 
 * This class runs the authoritative game simulation on the server.
 * It uses the ECS (Registry + Systems) to update game state.
 */
class GameServer {
public:
    GameServer();
    ~GameServer() = default;
    
    // Main loop
    void update(float deltaTime);
    
    // Entity management
    size_t createPlayer(uint8_t playerId);
    void removePlayer(uint8_t playerId);
    size_t getPlayerEntity(uint8_t playerId) const;
    
    // Input processing (from network)
    void processPlayerInput(uint8_t playerId, uint8_t inputFlags);
    
    // State access
    Registry& getRegistry() { return _registry; }
    const Registry& getRegistry() const { return _registry; }
    
    // Game state
    bool isGameOver() const { return _game_over; }
    uint32_t getScore() const { return _score; }
    
private:
    // Core ECS
    Registry _registry;
    
    // Systems (MUST NOT use SFML)
    std::unique_ptr<MovementSystem> _movement_system;
    std::unique_ptr<CollisionSystem> _collision_system;
    std::unique_ptr<ShooterSystem> _shooter_system;
    std::unique_ptr<SpawnSystem> _spawn_system;
    
    // Player mapping
    std::map<uint8_t, size_t> _player_entities;  // playerId -> entity index
    
    // Game state
    bool _game_over;
    uint32_t _score;
    float _elapsed_time;
    
    // Spawn timing
    float _last_enemy_spawn;
    float _enemy_spawn_interval;
    
    // Internal methods
    void spawnEnemy();
    void checkGameOver();
};
```

---

### Fichier: `RType-Game/GameServer.cpp` (NOUVEAU)

**1.2 - Implémenter le constructeur**

```cpp
// RType-Game/GameServer.cpp
#include "GameServer.hpp"
#include <iostream>

GameServer::GameServer()
    : _game_over(false)
    , _score(0)
    , _elapsed_time(0.0f)
    , _last_enemy_spawn(0.0f)
    , _enemy_spawn_interval(2.0f)  // Spawn enemy every 2 seconds
{
    std::cout << "[GAME_SERVER] Initializing..." << std::endl;
    
    // Register components in registry
    _registry.registerComponent<Position>();
    _registry.registerComponent<Velocity>();
    _registry.registerComponent<Health>();
    _registry.registerComponent<Controllable>();
    _registry.registerComponent<Damage>();
    
    std::cout << "[GAME_SERVER] Components registered" << std::endl;
    
    // Create systems (NO SFML DEPENDENCY!)
    _movement_system = std::make_unique<MovementSystem>(_registry);
    _collision_system = std::make_unique<CollisionSystem>(_registry);
    _shooter_system = std::make_unique<ShooterSystem>(_registry);
    _spawn_system = std::make_unique<SpawnSystem>(_registry);
    
    std::cout << "[GAME_SERVER] Systems created" << std::endl;
    std::cout << "[GAME_SERVER] Ready!" << std::endl;
}
```

**1.3 - Implémenter createPlayer()**

```cpp
size_t GameServer::createPlayer(uint8_t playerId) {
    std::cout << "[GAME_SERVER] Creating player entity for ID " 
              << (int)playerId << std::endl;
    
    // Create entity
    size_t entity = _registry.spawnEntity();
    
    // Add components
    _registry.addComponent<Position>(entity, Position{100.0f, 300.0f});
    _registry.addComponent<Velocity>(entity, Velocity{0.0f, 0.0f});
    _registry.addComponent<Health>(entity, Health{100, 100});
    _registry.addComponent<Controllable>(entity, Controllable{playerId});
    
    // Store mapping
    _player_entities[playerId] = entity;
    
    std::cout << "[GAME_SERVER] Player " << (int)playerId 
              << " spawned at entity #" << entity << std::endl;
    
    return entity;
}

void GameServer::removePlayer(uint8_t playerId) {
    auto it = _player_entities.find(playerId);
    if (it != _player_entities.end()) {
        _registry.killEntity(it->second);
        _player_entities.erase(it);
        
        std::cout << "[GAME_SERVER] Player " << (int)playerId 
                  << " removed" << std::endl;
    }
}

size_t GameServer::getPlayerEntity(uint8_t playerId) const {
    auto it = _player_entities.find(playerId);
    return (it != _player_entities.end()) ? it->second : 0;
}
```

**1.4 - Implémenter processPlayerInput()**

```cpp
void GameServer::processPlayerInput(uint8_t playerId, uint8_t inputFlags) {
    size_t entity = getPlayerEntity(playerId);
    if (entity == 0) {
        std::cerr << "[GAME_SERVER] WARNING: Player " << (int)playerId 
                  << " has no entity!" << std::endl;
        return;
    }
    
    // Get velocity component
    auto vel = _registry.getComponent<Velocity>(entity);
    if (!vel) return;
    
    // Movement speed (pixels per second)
    const float SPEED = 300.0f;
    
    // Parse input flags (5 bits: UP DOWN LEFT RIGHT SHOOT)
    vel->vx = 0.0f;
    vel->vy = 0.0f;
    
    if (inputFlags & 0x01) {  // UP
        vel->vy = -SPEED;
    }
    if (inputFlags & 0x02) {  // DOWN
        vel->vy = SPEED;
    }
    if (inputFlags & 0x04) {  // LEFT
        vel->vx = -SPEED;
    }
    if (inputFlags & 0x08) {  // RIGHT
        vel->vx = SPEED;
    }
    if (inputFlags & 0x10) {  // SHOOT
        // Call shooter system
        if (_shooter_system) {
            _shooter_system->shoot(entity);
        }
    }
    
    // Debug (can be removed)
    if (inputFlags != 0) {
        std::cout << "[GAME_SERVER] Player " << (int)playerId 
                  << " input: vx=" << vel->vx << " vy=" << vel->vy 
                  << " shoot=" << ((inputFlags & 0x10) ? "YES" : "NO") 
                  << std::endl;
    }
}
```

**1.5 - Implémenter update() - LA BOUCLE PRINCIPALE**

```cpp
void GameServer::update(float deltaTime) {
    if (_game_over) return;
    
    _elapsed_time += deltaTime;
    
    // 1. MOVEMENT SYSTEM
    if (_movement_system) {
        _movement_system->update(deltaTime);
    }
    
    // 2. COLLISION SYSTEM
    if (_collision_system) {
        _collision_system->update(deltaTime);
        
        // Check if collisions killed players
        for (auto& [playerId, entity] : _player_entities) {
            auto health = _registry.getComponent<Health>(entity);
            if (health && health->current <= 0) {
                std::cout << "[GAME_SERVER] Player " << (int)playerId 
                          << " died!" << std::endl;
                _game_over = true;
            }
        }
    }
    
    // 3. SPAWN SYSTEM
    if (_spawn_system) {
        _spawn_system->update(deltaTime);
    }
    
    // 4. ENEMY SPAWNING
    if (_elapsed_time - _last_enemy_spawn > _enemy_spawn_interval) {
        spawnEnemy();
        _last_enemy_spawn = _elapsed_time;
        
        // Increase difficulty over time
        if (_enemy_spawn_interval > 0.5f) {
            _enemy_spawn_interval -= 0.05f;
        }
    }
    
    // 5. CLEANUP dead entities
    _registry.cleanupDeadEntities();
    
    // Debug every 5 seconds
    static float debug_timer = 0.0f;
    debug_timer += deltaTime;
    if (debug_timer >= 5.0f) {
        std::cout << "[GAME_SERVER] Alive entities: " 
                  << _registry.getAliveCount() << std::endl;
        debug_timer = 0.0f;
    }
}
```

**1.6 - Implémenter spawnEnemy()**

```cpp
void GameServer::spawnEnemy() {
    size_t entity = _registry.spawnEntity();
    
    // Random Y position (between 50 and 550)
    float y = 50.0f + (rand() % 500);
    
    _registry.addComponent<Position>(entity, Position{1920.0f, y});
    _registry.addComponent<Velocity>(entity, Velocity{-200.0f, 0.0f});
    _registry.addComponent<Health>(entity, Health{50, 50});
    _registry.addComponent<Damage>(entity, Damage{10});
    
    std::cout << "[GAME_SERVER] Enemy spawned at y=" << y << std::endl;
    
    _score += 10;  // Score for surviving
}

void GameServer::checkGameOver() {
    // Check if all players are dead
    bool allDead = true;
    for (auto& [playerId, entity] : _player_entities) {
        auto health = _registry.getComponent<Health>(entity);
        if (health && health->current > 0) {
            allDead = false;
            break;
        }
    }
    
    if (allDead) {
        _game_over = true;
        std::cout << "[GAME_SERVER] GAME OVER! Final score: " 
                  << _score << std::endl;
    }
}
```

---

## 🎯 TÂCHE 2: Intégrer dans ServerRoom (Mardi après-midi)

### Fichier: `Networking/server/ServerRoom.cpp`

**2.1 - Remplacer RTypeGame par GameServer**

Dans `ServerRoom.hpp`, REMPLACE :

```cpp
// OLD:
// #include "RType-Game/RTypeGame.hpp"
// std::unique_ptr<RTypeGame> _game;

// NEW:
#include "RType-Game/GameServer.hpp"
std::unique_ptr<GameServer> _game;
```

**2.2 - Initialiser GameServer dans le constructeur**

```cpp
ServerRoom::ServerRoom(/* ... */)
{
    // ... existing init ...
    
    // CREATE GAME SERVER
    _game = std::make_unique<GameServer>();
    
    std::cout << "[SERVER_ROOM] GameServer initialized" << std::endl;
}
```

**2.3 - Connecter les INPUT packets à processPlayerInput()**

Dans `process_packet()`, REMPLACE le traitement INPUT :

```cpp
void ServerRoom::process_packet(std::shared_ptr<IPacket> packet, 
                                const udp::endpoint& sender)
{
    // ... client management (voir DEV_A_NETWORKING.md) ...
    
    if (packet->getType() == PacketType::INPUT) {
        auto inputPkt = std::static_pointer_cast<InputPacket>(packet);
        
        // Valider sequence (Dev A doit avoir implémenté ça)
        uint8_t playerId = inputPkt->playerId;
        uint32_t sequence = inputPkt->sequence;
        
        // ... validation sequence ...
        
        // FORWARD TO GAME SERVER
        _game->processPlayerInput(playerId, inputPkt->inputFlags);
    }
}
```

**2.4 - Appeler update() dans la loop serveur**

Trouve la méthode qui tourne en boucle (probablement `run()` ou une thread) :

```cpp
void ServerRoom::run() {
    auto lastUpdate = std::chrono::steady_clock::now();
    
    while (_running) {
        // Calculate delta time
        auto now = std::chrono::steady_clock::now();
        float dt = std::chrono::duration<float>(now - lastUpdate).count();
        lastUpdate = now;
        
        // UPDATE GAME LOGIC (60 FPS)
        if (dt >= 1.0f / 60.0f) {
            _game->update(dt);
        }
        
        // SEND GAME STATE (30 FPS)
        static auto lastTx = now;
        if (std::chrono::duration<float>(now - lastTx).count() >= 1.0f / 30.0f) {
            Tx();  // Dev A a modifié cette fonction
            lastTx = now;
        }
        
        // Sleep to avoid CPU 100%
        std::this_thread::sleep_for(std::chrono::milliseconds(10));
    }
}
```

**2.5 - Créer les entités joueurs quand ils se connectent**

Dans `addClient()` (Dev A a créé cette fonction), AJOUTE :

```cpp
uint8_t ServerRoom::addClient(const udp::endpoint& endpoint) {
    std::lock_guard<std::mutex> lock(_clients_mutex);
    
    uint8_t playerId = _next_player_id++;
    _clients.emplace(playerId, ClientInfo(endpoint, playerId));
    
    // CREATE PLAYER ENTITY IN GAME
    _game->createPlayer(playerId);
    
    std::cout << "[SERVER] Client " << endpoint << " assigned player ID " 
              << (int)playerId << " with entity created" << std::endl;
    
    return playerId;
}
```

Et dans `removeClient()` :

```cpp
void ServerRoom::removeClient(uint8_t playerId) {
    std::lock_guard<std::mutex> lock(_clients_mutex);
    
    // REMOVE FROM GAME
    _game->removePlayer(playerId);
    
    _clients.erase(playerId);
    
    std::cout << "[SERVER] Player " << (int)playerId << " removed" << std::endl;
}
```

---

## 🎯 TÂCHE 3: Adapter les Systems (Mardi soir)

### Problème: Tes systems (Dev D) utilisent peut-être SFML

**3.1 - Vérifier MovementSystem**

```cpp
// GameEngine/Physics/Systems/MovementSystem.hpp
#pragma once
#include "Registry/Registry.hpp"
#include "Components/Position.hpp"
#include "Components/Velocity.hpp"

class MovementSystem {
public:
    MovementSystem(Registry& registry) : _registry(registry) {}
    
    void update(float deltaTime) {
        // NO SFML HERE!
        auto& positions = _registry.getComponents<Position>();
        auto& velocities = _registry.getComponents<Velocity>();
        
        for (size_t i = 0; i < positions.size(); ++i) {
            if (positions[i] && velocities[i]) {
                positions[i]->x += velocities[i]->vx * deltaTime;
                positions[i]->y += velocities[i]->vy * deltaTime;
                
                // Clamp to screen bounds (0-1920, 0-1080)
                if (positions[i]->x < 0) positions[i]->x = 0;
                if (positions[i]->x > 1920) positions[i]->x = 1920;
                if (positions[i]->y < 0) positions[i]->y = 0;
                if (positions[i]->y > 1080) positions[i]->y = 1080;
            }
        }
    }
    
private:
    Registry& _registry;
};
```

**3.2 - Vérifier CollisionSystem (Dev D doit aider ici)**

```cpp
// GameEngine/Physics/Systems/CollisionSystem.hpp
#pragma once
#include "Registry/Registry.hpp"
#include "Components/Position.hpp"
#include "Components/Health.hpp"
#include "Components/Damage.hpp"
#include <cmath>

class CollisionSystem {
public:
    CollisionSystem(Registry& registry) : _registry(registry) {}
    
    void update(float deltaTime) {
        // NO SFML! Use pure math
        auto& positions = _registry.getComponents<Position>();
        auto& healths = _registry.getComponents<Health>();
        auto& damages = _registry.getComponents<Damage>();
        
        // Simple circle collision (radius = 32)
        const float COLLISION_RADIUS = 32.0f;
        
        for (size_t i = 0; i < positions.size(); ++i) {
            if (!positions[i] || !healths[i]) continue;
            
            for (size_t j = i + 1; j < positions.size(); ++j) {
                if (!positions[j] || !damages[j]) continue;
                
                // Distance between entities
                float dx = positions[i]->x - positions[j]->x;
                float dy = positions[i]->y - positions[j]->y;
                float dist = std::sqrt(dx * dx + dy * dy);
                
                if (dist < COLLISION_RADIUS * 2) {
                    // COLLISION!
                    healths[i]->current -= damages[j]->value;
                    
                    std::cout << "[COLLISION] Entity " << i << " hit by " 
                              << j << " (-" << damages[j]->value << " HP)" 
                              << std::endl;
                    
                    // Kill the projectile
                    _registry.killEntity(j);
                }
            }
        }
    }
    
private:
    Registry& _registry;
};
```

**3.3 - ShooterSystem (simplifié)**

```cpp
// GameEngine/Physics/Systems/ShooterSystem.hpp
#pragma once
#include "Registry/Registry.hpp"
#include "Components/Position.hpp"
#include "Components/Velocity.hpp"
#include "Components/Damage.hpp"

class ShooterSystem {
public:
    ShooterSystem(Registry& registry) : _registry(registry) {}
    
    void shoot(size_t shooterEntity) {
        auto pos = _registry.getComponent<Position>(shooterEntity);
        if (!pos) return;
        
        // Create bullet entity
        size_t bullet = _registry.spawnEntity();
        
        _registry.addComponent<Position>(bullet, Position{pos->x + 50, pos->y});
        _registry.addComponent<Velocity>(bullet, Velocity{800.0f, 0.0f});
        _registry.addComponent<Damage>(bullet, Damage{25});
        
        std::cout << "[SHOOTER] Bullet fired from entity " << shooterEntity 
                  << std::endl;
    }
    
private:
    Registry& _registry;
};
```

**3.4 - SpawnSystem (optionnel)**

```cpp
// GameEngine/Physics/Systems/SpawnSystem.hpp
#pragma once
#include "Registry/Registry.hpp"

class SpawnSystem {
public:
    SpawnSystem(Registry& registry) : _registry(registry) {}
    
    void update(float deltaTime) {
        // Pour l'instant, le spawn est géré dans GameServer::spawnEnemy()
        // Ce system peut être vide ou gérer des spawns avancés
    }
    
private:
    Registry& _registry;
};
```

---

## 🎯 TÂCHE 4: CMakeLists (Mardi soir)

### Ajouter GameServer à la compilation

**4.1 - Modifier RType-Game/CMakeLists.txt**

```cmake
# RType-Game/CMakeLists.txt

add_library(rtype_game STATIC
    RTypeGame.cpp
    GameServer.cpp  # ADD THIS
    # ... autres fichiers ...
)

target_include_directories(rtype_game PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}
    ${CMAKE_CURRENT_SOURCE_DIR}/../GameEngine
    ${CMAKE_CURRENT_SOURCE_DIR}/../Include
)

target_link_libraries(rtype_game
    game_engine
    # NO SFML for GameServer!
)
```

---

## ✅ Checklist de validation

### Mardi soir - Tu dois pouvoir démontrer :

- [ ] **Compilation:**
  - [ ] `./build.sh` compile sans erreurs
  - [ ] Aucun `#include <SFML/...>` dans GameServer.cpp

- [ ] **Server lance sans GUI:**
  - [ ] `./r-type_server` démarre sans ouvrir de fenêtre
  - [ ] Les logs montrent `[GAME_SERVER] Initializing...`
  - [ ] Les logs montrent `[GAME_SERVER] Ready!`

- [ ] **Player spawning:**
  - [ ] Connecter 1 client → logs: `[GAME_SERVER] Creating player entity for ID 1`
  - [ ] Connecter 2e client → logs: `Player 2 spawned at entity #X`

- [ ] **Input processing:**
  - [ ] Bouger un joueur → logs: `[GAME_SERVER] Player 1 input: vx=300 vy=0`
  - [ ] Tirer → logs: `[SHOOTER] Bullet fired from entity X`

- [ ] **Game loop:**
  - [ ] Les logs montrent `[GAME_SERVER] Alive entities: X` toutes les 5 sec
  - [ ] Les logs montrent `[GAME_SERVER] Enemy spawned` toutes les 2 sec

### Mercredi matin - Validation complète :

- [ ] **Multi-joueurs:**
  - [ ] 2 clients connectés simultanément
  - [ ] Les 2 joueurs apparaissent sur l'écran de chaque client
  - [ ] Les 2 joueurs peuvent bouger indépendamment

- [ ] **Physics:**
  - [ ] Les joueurs se déplacent à la bonne vitesse
  - [ ] Les collisions fonctionnent (joueur touché par ennemi = HP baisse)
  - [ ] Les ennemis spawent régulièrement

---

## 🧪 Script de test

**test_gameserver.sh:**

```bash
#!/bin/bash

echo "=== TEST 1: Compilation ==="
./build.sh
if [ $? -ne 0 ]; then
    echo "❌ Compilation failed"
    exit 1
fi
echo "✅ Compilation OK"

echo ""
echo "=== TEST 2: Server starts ==="
timeout 5 ./r-type_server &
sleep 2
if pgrep -x "r-type_server" > /dev/null; then
    echo "✅ Server running"
    killall r-type_server
else
    echo "❌ Server crashed"
    exit 1
fi

echo ""
echo "=== TEST 3: No SFML dependency ==="
if ldd ./r-type_server | grep -q "libsfml-graphics"; then
    echo "⚠️  WARNING: Server still depends on SFML graphics"
else
    echo "✅ No SFML graphics dependency"
fi

echo ""
echo "✅ ALL TESTS PASSED"
```

Lance avec :
```bash
chmod +x test_gameserver.sh
./test_gameserver.sh
```

---

## 🐛 Debug tips

**Problème: Compilation error "GameServer.hpp not found"**
```bash
# Vérifie les includes dans CMakeLists.txt
cat RType-Game/CMakeLists.txt | grep include_directories
```

**Problème: Server crash au démarrage**
```bash
# Lance avec GDB
gdb ./r-type_server
(gdb) run
# Quand ça crash:
(gdb) backtrace
```

**Problème: Joueur ne bouge pas**
```bash
# Ajoute des prints dans processPlayerInput()
# Vérifie que inputFlags != 0
# Vérifie que Velocity est bien modifié
# Vérifie que MovementSystem::update() est appelé
```

**Problème: Ennemis ne spawent pas**
```bash
# Vérifie les logs: "[GAME_SERVER] Enemy spawned"
# Vérifie _elapsed_time dans update()
# Ajoute un print au début de spawnEnemy()
```

---

## 📞 Communication

**Dépendances:**
- **Dev A:** Attend ses Quick Wins (sequences, multi-clients) avant de tester multi-joueurs
- **Dev D:** Coordonne avec lui pour les Systems (collision, shooter, spawn)
- **Dev C:** Il va intégrer la physics après toi

**Blockers potentiels:**
- Si les Systems de Dev D utilisent SFML → Demande-lui de refactor
- Si Registry manque de méthodes → Demande à Dev C

**Daily Checkpoint:** 
- Lundi 18h: "J'ai créé GameServer.hpp/cpp, compilation OK"
- Mardi 18h: "Server tourne headless, 1 joueur bouge"
- Mercredi 18h: "2 joueurs simultanés, collisions OK"

---

## ⏱️ Timeline détaillée

### Mardi
| Heure | Tâche | Durée |
|-------|-------|-------|
| 09h00 | Setup branch `dev/game-logic-server` | 5 min |
| 09h05 | Tâche 1.1-1.2: GameServer.hpp + constructeur | 30 min |
| 09h35 | Tâche 1.3: createPlayer/removePlayer | 20 min |
| 09h55 | Tâche 1.4: processPlayerInput | 20 min |
| 10h15 | **PAUSE** ☕ | 10 min |
| 10h25 | Tâche 1.5: update() loop | 30 min |
| 10h55 | Tâche 1.6: spawnEnemy | 15 min |
| 11h10 | **TEST 1** - Compile GameServer | 10 min |
| 11h20 | Tâche 2.1-2.2: Intégrer dans ServerRoom | 20 min |
| 11h40 | Tâche 2.3-2.4: INPUT + update loop | 30 min |
| 12h10 | **PAUSE DÉJEUNER** 🍕 | 50 min |
| 13h00 | Tâche 2.5: createPlayer dans addClient | 15 min |
| 13h15 | **TEST 2** - Server headless | 15 min |
| 13h30 | Tâche 3.1-3.4: Refactor Systems | 90 min |
| 15h00 | **PAUSE** ☕ | 15 min |
| 15h15 | Tâche 4.1: CMakeLists | 15 min |
| 15h30 | **TEST 3** - Full compilation | 15 min |
| 15h45 | **FINAL TEST** - 1 player moves | 30 min |
| 16h15 | Debug + polish | 45 min |
| 17h00 | Commit + push | 15 min |

### Mercredi matin (si besoin)
| Heure | Tâche | Durée |
|-------|-------|-------|
| 09h00 | Merge avec branch de Dev A | 30 min |
| 09h30 | Test multi-clients complet | 30 min |
| 10h00 | Fix bugs si nécessaire | 60 min |
| 11h00 | Validation finale avec toute l'équipe | 30 min |

---

## 🎉 Objectif réussi si...

Mardi 18h, tu peux lancer cette démo :

```bash
# Terminal 1 - Server (NO WINDOW!)
./r-type_server
# Tu vois:
# [GAME_SERVER] Initializing...
# [GAME_SERVER] Ready!
# [SERVER] Client xxx assigned player ID 1 with entity created
# [GAME_SERVER] Player 1 input: vx=300 vy=0
# [SHOOTER] Bullet fired from entity 0
# [GAME_SERVER] Enemy spawned at y=234
# [COLLISION] Entity 0 hit by 5 (-10 HP)

# Terminal 2 - Client
./r-type_client
# Tu peux bouger, tirer, voir les ennemis
```

✅ **Si le serveur tourne SANS fenêtre et le joueur bouge, c'est GAGNÉ!**

---

## 💪 Motivation

**Pourquoi c'est la tâche la plus importante ?**
- Sans toi, le serveur ne peut pas tourner → projet bloqué
- C'est le **cœur** du Track #2 (server authoritative)
- Si ça marche Mardi, le reste de la semaine sera easy

**T'es le boss de cette mission!** 🚀

Les autres devs comptent sur toi. Dev A fait les packets, mais sans ton GameServer, ça sert à rien.

**Take your time, test souvent, et n'hésite pas à demander de l'aide!**

---

# 📅 MERCREDI 30 - Synchronisation Client-Server (5h)

## Vue d'ensemble Mercredi

Mardi tu as créé **GameServer** qui tourne côté serveur. Mercredi = **synchroniser** le client avec le serveur.

**Objectif:** Client affiche exactement ce que le serveur calcule

---

## 🎯 TÂCHE MERCREDI 1: Synchronisation Client-Server (3h)

### Problème actuel

Le client a sa propre game logic (locale) qui n'est pas synchronisée avec le serveur. Il faut **remplacer la logique locale par les GameStates reçus du serveur**.

**1.1 - Modifier RTypeGame pour utiliser GameState réseau (09h - 10h30)**

```cpp
// RType-Game/RTypeGame.hpp

class RTypeGame {
private:
    // OLD: Local game logic
    // std::unique_ptr<GameLogic> _local_logic;  // ❌ DELETE
    
    // NEW: Network-driven game state
    Registry _client_registry;  // Client-side copy of server state
    bool _network_mode;
    uint32_t _last_received_frame;
    
public:
    RTypeGame();
    
    // NEW methods
    void enableNetworkMode(bool enable) { _network_mode = enable; }
    void applyGameState(const GameStatePacket& gameState);
    Registry& getClientRegistry() { return _client_registry; }
};
```

**1.2 - Implémenter applyGameState() (10h30 - 11h30)**

Cette méthode **écrase** le registry client avec l'état du serveur :

```cpp
// RType-Game/RTypeGame.cpp

void RTypeGame::applyGameState(const GameStatePacket& gameState) {
    if (!_network_mode) return;
    
    // Vérifier que ce n'est pas un vieux paquet
    if (gameState.frameNumber <= _last_received_frame) {
        std::cout << "[CLIENT] Ignoring old GameState (frame " 
                  << gameState.frameNumber << " <= " << _last_received_frame 
                  << ")" << std::endl;
        return;
    }
    
    _last_received_frame = gameState.frameNumber;
    
    std::cout << "[CLIENT] Applying GameState frame " << gameState.frameNumber 
              << " with " << gameState.entities.size() << " entities" 
              << std::endl;
    
    // ÉTAPE 1: Marquer toutes les entités actuelles comme "à vérifier"
    std::set<uint32_t> receivedIds;
    for (const auto& snapshot : gameState.entities) {
        receivedIds.insert(snapshot.entityId);
    }
    
    // ÉTAPE 2: Supprimer les entités qui n'existent plus côté serveur
    for (size_t i = 0; i < _client_registry.getMaxEntities(); ++i) {
        if (_client_registry.isAlive(i)) {
            if (receivedIds.find(i) == receivedIds.end()) {
                // Cette entité n'est plus dans le GameState → kill
                _client_registry.killEntity(i);
                std::cout << "[CLIENT] Entity " << i << " removed (not in server state)" 
                          << std::endl;
            }
        }
    }
    
    // ÉTAPE 3: Créer/Mettre à jour toutes les entités du serveur
    for (const auto& snapshot : gameState.entities) {
        uint32_t eid = snapshot.entityId;
        
        // Vérifier si l'entité existe déjà
        if (!_client_registry.isAlive(eid)) {
            // Créer nouvelle entité
            size_t newEntity = _client_registry.spawnEntityAt(eid);
            
            // Ajouter components basés sur le type
            _client_registry.addComponent<Position>(eid, Position{snapshot.x, snapshot.y});
            _client_registry.addComponent<Velocity>(eid, Velocity{snapshot.vx, snapshot.vy});
            
            if (snapshot.health > 0) {
                _client_registry.addComponent<Health>(eid, Health{snapshot.health, 100});
            }
            
            // Type-specific components
            if (snapshot.type == 1) {  // PLAYER
                _client_registry.addComponent<Controllable>(eid, Controllable{0});
                std::cout << "[CLIENT] Created player entity #" << eid << std::endl;
            } else if (snapshot.type == 2) {  // ENEMY
                std::cout << "[CLIENT] Created enemy entity #" << eid << std::endl;
            } else if (snapshot.type == 3) {  // BULLET
                std::cout << "[CLIENT] Created bullet entity #" << eid << std::endl;
            }
        } else {
            // Mettre à jour entité existante
            auto pos = _client_registry.getComponent<Position>(eid);
            if (pos) {
                pos->x = snapshot.x;
                pos->y = snapshot.y;
            }
            
            auto vel = _client_registry.getComponent<Velocity>(eid);
            if (vel) {
                vel->vx = snapshot.vx;
                vel->vy = snapshot.vy;
            }
            
            auto health = _client_registry.getComponent<Health>(eid);
            if (health) {
                health->current = snapshot.health;
            }
        }
    }
    
    std::cout << "[CLIENT] GameState applied - " 
              << _client_registry.getAliveCount() << " entities alive" 
              << std::endl;
}
```

**IMPORTANT:** Il faut ajouter `spawnEntityAt()` dans Registry si ça n'existe pas :

```cpp
// GameEngine/Registry/Registry.hpp
class Registry {
public:
    // Existing
    size_t spawnEntity();
    
    // NEW - Spawn entity at specific index (for network sync)
    size_t spawnEntityAt(size_t index);
};

// GameEngine/Registry/Registry.cpp
size_t Registry::spawnEntityAt(size_t index) {
    if (index >= _entities.size()) {
        _entities.resize(index + 1, false);
        // Resize all component arrays too
        for (auto& [type, array] : _components) {
            array->resize(index + 1);
        }
    }
    
    _entities[index] = true;
    return index;
}
```

**1.3 - Recevoir GameState dans ClientRoom (11h30 - 12h)**

```cpp
// Networking/client/ClientRoom.cpp

void ClientRoom::process_packet(std::shared_ptr<IPacket> packet) {
    if (packet->getType() == PacketType::GAME_STATE) {
        auto gameState = std::static_pointer_cast<GameStatePacket>(packet);
        
        std::cout << "[CLIENT] Received GameState frame " 
                  << gameState->frameNumber << " with " 
                  << gameState->entities.size() << " entities" 
                  << std::endl;
        
        // APPLIQUER AU JEU
        _game->applyGameState(*gameState);
    }
    else if (packet->getType() == PacketType::PONG) {
        // ... existing PONG handling ...
    }
    // ... autres types ...
}
```

**1.4 - Render les entités synchronisées (12h - 12h30)**

```cpp
// RType-Game/RTypeGame.cpp - Dans render()

void RTypeGame::render() {
    if (!_backend) return;
    
    _backend->clear();
    
    // Render background
    // ...
    
    if (_network_mode) {
        // NETWORK MODE: Render from client registry (server state)
        renderNetworkEntities();
    } else {
        // LOCAL MODE: Render from local logic
        renderLocalEntities();
    }
    
    // UI overlay
    renderUI();
    
    _backend->display();
}

void RTypeGame::renderNetworkEntities() {
    auto& positions = _client_registry.getComponents<Position>();
    auto& healths = _client_registry.getComponents<Health>();
    
    for (size_t i = 0; i < positions.size(); ++i) {
        if (!positions[i]) continue;
        
        // Déterminer le sprite basé sur le type
        std::string spriteName;
        
        if (_client_registry.getComponent<Controllable>(i)) {
            spriteName = "player";  // Player ship
        } else if (healths[i] && _client_registry.getComponent<Damage>(i)) {
            spriteName = "enemy";   // Enemy
        } else if (_client_registry.getComponent<Damage>(i)) {
            spriteName = "bullet";  // Bullet
        } else {
            spriteName = "default";
        }
        
        // Render sprite
        _backend->drawSprite(spriteName, positions[i]->x, positions[i]->y);
        
        // Render health bar si applicable
        if (healths[i]) {
            float healthPercent = (float)healths[i]->current / healths[i]->max;
            _backend->drawRectangle(
                positions[i]->x - 20, 
                positions[i]->y - 30,
                40 * healthPercent, 
                4,
                {0, 255, 0, 255}
            );
        }
    }
}
```

---

## 🎯 TÂCHE MERCREDI 2: Debug Desync (2h)

### Problème: Client et serveur pas synchronisés

**2.1 - Logger les différences (13h30 - 14h30)**

```cpp
// RType-Game/RTypeGame.cpp - Ajouter debug logging

void RTypeGame::applyGameState(const GameStatePacket& gameState) {
    // ... existing code ...
    
    #ifdef DEBUG_SYNC
    // Log différences
    std::cout << "\n=== SYNC DEBUG ===" << std::endl;
    std::cout << "Server frame: " << gameState.frameNumber << std::endl;
    std::cout << "Server entities: " << gameState.entities.size() << std::endl;
    std::cout << "Client entities before: " << _client_registry.getAliveCount() << std::endl;
    
    for (const auto& snapshot : gameState.entities) {
        std::cout << "  Entity " << snapshot.entityId 
                  << " type=" << (int)snapshot.type
                  << " pos=(" << snapshot.x << "," << snapshot.y << ")"
                  << " vel=(" << snapshot.vx << "," << snapshot.vy << ")"
                  << " hp=" << snapshot.health
                  << std::endl;
    }
    
    std::cout << "Client entities after: " << _client_registry.getAliveCount() << std::endl;
    std::cout << "==================\n" << std::endl;
    #endif
    
    // ... rest of apply ...
}
```

Compile avec debug:
```bash
./build.sh -DDEBUG_SYNC=ON
```

**2.2 - Vérifier positions entités (14h30 - 15h)**

Problème courant: Les positions ne correspondent pas.

**Causes possibles:**
1. Server utilise des coordonnées différentes
2. Sérialisation/Désérialisation incorrecte
3. Ordre des bytes incorrect (endianness)

**Test:**

```cpp
// tests/test_gamestate_serialization.cpp
#include "Packets/GameStatePacket.hpp"
#include <iostream>

int main() {
    // Create test GameState
    GameStatePacket original;
    original.frameNumber = 42;
    
    EntitySnapshot player;
    player.entityId = 0;
    player.type = 1;
    player.x = 123.45f;
    player.y = 678.90f;
    player.vx = 300.0f;
    player.vy = 0.0f;
    player.health = 75;
    
    original.entities.push_back(player);
    
    // Serialize
    std::vector<uint8_t> data = original.serialize();
    
    std::cout << "Serialized size: " << data.size() << " bytes" << std::endl;
    
    // Deserialize
    GameStatePacket restored;
    restored.deserialize(data);
    
    // Verify
    std::cout << "Original frame: " << original.frameNumber << std::endl;
    std::cout << "Restored frame: " << restored.frameNumber << std::endl;
    
    std::cout << "Original entity count: " << original.entities.size() << std::endl;
    std::cout << "Restored entity count: " << restored.entities.size() << std::endl;
    
    if (restored.entities.size() > 0) {
        auto& e = restored.entities[0];
        std::cout << "Entity ID: " << e.entityId << " (expected 0)" << std::endl;
        std::cout << "Type: " << (int)e.type << " (expected 1)" << std::endl;
        std::cout << "Position: (" << e.x << ", " << e.y << ")" << std::endl;
        std::cout << "Expected: (123.45, 678.90)" << std::endl;
        std::cout << "Velocity: (" << e.vx << ", " << e.vy << ")" << std::endl;
        std::cout << "Health: " << e.health << " (expected 75)" << std::endl;
        
        // Check precision
        float diff_x = std::abs(e.x - 123.45f);
        float diff_y = std::abs(e.y - 678.90f);
        
        if (diff_x < 0.01f && diff_y < 0.01f) {
            std::cout << "\n✅ Serialization OK!" << std::endl;
            return 0;
        } else {
            std::cout << "\n❌ Position mismatch! (diff_x=" << diff_x 
                      << ", diff_y=" << diff_y << ")" << std::endl;
            return 1;
        }
    }
    
    return 1;
}
```

Compile et run:
```bash
g++ -std=c++17 tests/test_gamestate_serialization.cpp \
    -I RType-Game -I Include \
    -o test_serialization

./test_serialization
```

**2.3 - Fix bugs de synchronisation (15h - 15h30)**

Si les positions sont incorrectes, vérifie:

```cpp
// RType-Game/Packets/GameStatePacket.cpp

std::vector<uint8_t> GameStatePacket::serialize() const {
    // ... existing code ...
    
    // Pour chaque float, ATTENTION à l'ordre des bytes
    for (const auto& entity : entities) {
        // X position (4 bytes)
        uint32_t x_bits;
        memcpy(&x_bits, &entity.x, sizeof(float));  // ✅ CORRECT
        
        // NOT THIS:
        // uint32_t x_bits = *(uint32_t*)&entity.x;  // ❌ Aliasing undefined
        
        data.push_back((x_bits >> 24) & 0xFF);
        data.push_back((x_bits >> 16) & 0xFF);
        data.push_back((x_bits >> 8) & 0xFF);
        data.push_back(x_bits & 0xFF);
        
        // ... same for y, vx, vy ...
    }
    
    return data;
}
```

---

## ✅ Checklist Mercredi soir (18h)

### Validation Synchronisation

- [ ] **applyGameState() implémenté:**
  - [ ] Crée nouvelles entités du serveur
  - [ ] Met à jour entités existantes
  - [ ] Supprime entités qui n'existent plus côté serveur

- [ ] **Client render network mode:**
  - [ ] Utilise `_client_registry` au lieu de logique locale
  - [ ] Players visibles
  - [ ] Enemies visibles
  - [ ] Bullets visibles

- [ ] **Debug logging:**
  - [ ] Logs montrent "Received GameState frame X with Y entities"
  - [ ] Logs montrent "Entity Z created/updated/removed"
  - [ ] Positions correctes dans les logs

- [ ] **Test de sérialisation:**
  - [ ] test_serialization passe
  - [ ] Positions identiques avant/après serialization
  - [ ] Pas de perte de précision

### Test d'intégration Mercredi

```bash
# Terminal 1 - Server (Dev A a activé debug)
./r-type_server

# Terminal 2 - Client 1 (toi avec debug)
./r-type_client

# Terminal 3 - Client 2
./r-type_client

# Résultat attendu:
# ✅ Client 1 voit son joueur (entity #0)
# ✅ Client 1 voit le joueur de Client 2 (entity #1)
# ✅ Les 2 clients voient les ennemis au même endroit
# ✅ Quand un client bouge, l'autre le voit bouger
# ✅ Quand un client tire, l'autre voit le bullet
```

---

## 🐛 Debug tips Mercredi

**Problème: Client ne voit aucune entité**
```bash
# Vérifie que ClientRoom appelle applyGameState()
# Vérifie que _network_mode est true
# Vérifie que GameStatePacket n'est pas vide
# Ajoute un print au début de applyGameState()
```

**Problème: Entités apparaissent au mauvais endroit**
```bash
# Run le test de sérialisation
# Vérifie l'ordre des bytes (big-endian vs little-endian)
# Compare les logs client et serveur
```

**Problème: Entités clignotent (apparaissent/disparaissent)**
```bash
# Vérifie que frameNumber augmente
# Vérifie que tu ne traites pas les vieux packets
# Vérifie la logique de suppression des entités
```

**Problème: Un joueur voit l'autre mais pas l'inverse**
```bash
# Vérifie que le serveur broadcast à TOUS les clients (Dev A)
# Vérifie que chaque client a un playerId unique
# Vérifie les logs serveur: "Sent GameState to player X, Y"
```

---

## 📞 Communication Mercredi

**09h - Meeting:**
- Présenter GameServer (toi)
- Dev A explique les packets disponibles
- Plan d'intégration

**13h - Checkpoint:**
- Montrer applyGameState() fonctionnel
- Débloquer si problème

**15h - Session debug avec Dev A:**
- Si desync persiste
- Comparer logs client/serveur
- Fix ensemble

**18h - DÉMO:**
- 2 joueurs qui se voient
- **SI ÇA MARCHE = VICTOIRE!** 🎉

---

## ⏱️ Timeline Mercredi

| Heure | Tâche | Status |
|-------|-------|--------|
| 09h00 | Meeting intégration | Tous |
| 09h30 | Modifier RTypeGame.hpp | Solo |
| 10h30 | Implémenter applyGameState() | Solo |
| 11h30 | Intégrer dans ClientRoom | Solo |
| 12h00 | **PAUSE DÉJEUNER** | - |
| 12h30 | Render network entities | Solo |
| 13h30 | Debug logging | Solo |
| 14h30 | Test sérialisation | Solo |
| 15h00 | Fix bugs avec Dev A | Pair |
| 16h30 | Tests complets | Tous |
| 17h30 | Polish | Solo |
| 18h00 | **DÉMO VALIDATION** | Tous |

---

## 🎉 Objectif Mercredi réussi si...

**18h - Démo synchronisation:**

```bash
# Server + 2 clients
./r-type_server &
./r-type_client &  # Client 1
./r-type_client &  # Client 2

# Test 1: Visibility
# ✅ Client 1 voit son vaisseau
# ✅ Client 1 voit le vaisseau de Client 2
# ✅ Client 2 voit son vaisseau
# ✅ Client 2 voit le vaisseau de Client 1

# Test 2: Movement
# Client 1 bouge vers la droite
# ✅ Client 2 voit Client 1 bouger en temps réel

# Test 3: Shooting
# Client 1 tire (SPACE)
# ✅ Client 2 voit le bullet de Client 1

# Test 4: Enemies
# ✅ Les 2 clients voient les ennemis au même endroit
# ✅ Les 2 clients voient les collisions
```

**Si tous ces tests passent, Mercredi est VALIDÉ! 🚀**

---

# 📅 JEUDI/VENDREDI - Polish + Optimisations (10h)

## Vue d'ensemble Jeudi-Vendredi

Mercredi = intégration réussie. Jeudi-Vendredi = **polish gameplay** + optimisations.

**Objectif:** Gameplay fluide, balancé, fun!

---

## 🎯 TÂCHE JEUDI 1: Optimisation GameServer (4h)

**1.1 - Profiler performance (09h - 11h)**

```bash
# Build avec profiling
cmake -DCMAKE_BUILD_TYPE=RelWithDebInfo ..
make

# Run avec valgrind
valgrind --tool=callgrind ./r-type_server &
SERVER_PID=$!

# Connect 10 clients, play 2 minutes
for i in {1..10}; do
    ./r-type_client --auto-play &
done

sleep 120

# Stop server
kill $SERVER_PID

# Analyze
kcachegrind callgrind.out.*

# Identifier hotspots (fonctions qui prennent le plus de temps)
```

**Optimisations communes:**

```cpp
// GameServer.cpp

// Opt 1: Éviter allocations dans la loop
void GameServer::update(float deltaTime) {
    // ❌ BAD: Allocation chaque frame
    // std::vector<Entity> entities = _registry.getEntities();
    
    // ✅ GOOD: Réutiliser buffer
    _entity_buffer.clear();
    _registry.getEntities(_entity_buffer);  // Fill existing buffer
}

// Opt 2: Broadphase pour collisions
void GameServer::updateCollisions() {
    // ❌ BAD: O(n²) check all pairs
    // for (auto e1 : entities) {
    //     for (auto e2 : entities) {
    //         checkCollision(e1, e2);
    //     }
    // }
    
    // ✅ GOOD: Spatial hash grid
    _spatial_grid.clear();
    for (auto entity : entities) {
        _spatial_grid.insert(entity);
    }
    for (auto entity : entities) {
        auto nearby = _spatial_grid.getNearby(entity);
        for (auto other : nearby) {
            checkCollision(entity, other);
        }
    }
}

// Opt 3: Limit broadcast rate
void GameServer::broadcastState() {
    // ❌ BAD: Send every frame (60Hz)
    // send(_current_state);
    
    // ✅ GOOD: Send at 20Hz (sufficient for gameplay)
    if (_frame_count % 3 == 0) {
        send(_current_state);
    }
}
```

**1.2 - Tuning gameplay (11h - 13h)**

```cpp
// RType-Game/GameConfig.hpp (NOUVEAU)

struct GameConfig {
    // Player
    float PLAYER_SPEED = 300.0f;
    int PLAYER_MAX_HEALTH = 100;
    float PLAYER_SHOOT_COOLDOWN = 0.25f;  // 4 shots/sec
    
    // Enemies
    float ENEMY_SPEED = 150.0f;
    int ENEMY_HEALTH = 50;
    float ENEMY_SPAWN_INTERVAL = 2.0f;
    
    // Bullets
    float BULLET_SPEED = 800.0f;
    int BULLET_DAMAGE = 25;
    float BULLET_LIFETIME = 3.0f;
    
    // Waves
    int WAVE_ENEMY_COUNT_BASE = 5;
    float WAVE_DIFFICULTY_MULTIPLIER = 1.2f;
};

// GameServer.cpp
void GameServer::init() {
    _config.load("config/game.json");  // Load from file
    
    // Or use defaults
    _config = GameConfig();
}

void GameServer::tuneBalance() {
    // Si trop facile:
    _config.ENEMY_SPEED *= 1.1f;
    _config.ENEMY_SPAWN_INTERVAL *= 0.9f;
    
    // Si trop dur:
    _config.PLAYER_MAX_HEALTH += 20;
    _config.BULLET_DAMAGE += 5;
}
```

**Test balancing:**
```bash
# Test avec 4 joueurs
./r-type_server &
./r-type_client &
./r-type_client &
./r-type_client &
./r-type_client &

# Jouer 10 minutes
# Noter:
# - Tous les joueurs meurent avant vague 5? → Trop dur
# - Joueurs atteignent vague 20 facilement? → Trop facile
# - Sweet spot: Vague 8-12 après 10 minutes

# Ajuster config et re-test
```

---

## 🎯 TÂCHE VENDREDI 1: Bugs fixes + Polish (6h)

**1.1 - Fix bugs connus (09h - 12h)**

**Bug 1: Bullets passent à travers enemies**
```cpp
// CollisionSystem.cpp

void CollisionSystem::checkBulletEnemyCollision(Entity bullet, Entity enemy) {
    // BUG: Hitbox trop petite
    // float BULLET_RADIUS = 2.0f;  // ❌ Trop petit
    
    // FIX:
    float BULLET_RADIUS = 5.0f;  // ✅ Plus réaliste
    
    // Also check velocity for fast bullets (tunneling)
    auto& vel = registry.getComponent<VelocityComponent>(bullet);
    float speed = std::sqrt(vel.vx * vel.vx + vel.vy * vel.vy);
    
    if (speed > 1000.0f) {
        // Fast bullet: check line segment vs circle
        if (lineCircleIntersect(prevPos, currentPos, enemyPos, enemyRadius)) {
            applyDamage(enemy, bulletDamage);
            destroyEntity(bullet);
        }
    }
}
```

**Bug 2: Score pas synchronisé**
```cpp
// GameServer.cpp

void GameServer::onEnemyKilled(Entity enemy, uint8_t killerPlayerId) {
    // BUG: Score pas incrémenté
    // ❌ Pas de tracking
    
    // FIX:
    _player_scores[killerPlayerId] += 100;  // ✅ Track score
    
    // Broadcast score update
    auto packet = std::make_shared<ScoreUpdatePacket>();
    packet->playerId = killerPlayerId;
    packet->newScore = _player_scores[killerPlayerId];
    broadcastPacket(packet);
    
    std::cout << "[GAME] Player " << (int)killerPlayerId 
              << " score: " << _player_scores[killerPlayerId] << std::endl;
}
```

**Bug 3: Enemies spawn hors écran**
```cpp
// SpawnSystem.cpp

void SpawnSystem::spawnEnemy() {
    // BUG: x peut être > 1920
    // float x = rand() % 2000;  // ❌ Out of bounds
    
    // FIX:
    float x = 1920 + 50;  // ✅ Spawn just off-screen right
    float y = rand() % 1080;  // Random y within screen
    
    // Clamp y to avoid edges
    y = std::max(50.0f, std::min(1030.0f, y));
}
```

**1.2 - Polish features (13h30 - 15h30)**

**Feature 1: Respawn system**
```cpp
// GameServer.cpp

void GameServer::onPlayerDeath(Entity player, uint8_t playerId) {
    std::cout << "[GAME] Player " << (int)playerId << " died" << std::endl;
    
    // Remove player entity
    _registry.killEntity(player);
    
    // Schedule respawn after 3 seconds
    _respawn_timers[playerId] = 3.0f;
}

void GameServer::update(float deltaTime) {
    // ... existing update ...
    
    // Check respawn timers
    for (auto& [playerId, timer] : _respawn_timers) {
        timer -= deltaTime;
        
        if (timer <= 0) {
            respawnPlayer(playerId);
            _respawn_timers.erase(playerId);
        }
    }
}

void GameServer::respawnPlayer(uint8_t playerId) {
    auto entity = _registry.spawnEntity();
    
    _registry.addComponent<TransformComponent>(entity, TransformComponent{100, 540});
    _registry.addComponent<VelocityComponent>(entity, VelocityComponent{0, 0});
    _registry.addComponent<HealthComponent>(entity, HealthComponent{100, 100});
    _registry.addComponent<ControllableComponent>(entity, ControllableComponent{playerId});
    
    std::cout << "[GAME] Player " << (int)playerId << " respawned" << std::endl;
    
    // Notify clients
    auto packet = std::make_shared<SpawnEntityPacket>();
    packet->entityId = entity;
    packet->entityType = EntityType::PLAYER;
    packet->x = 100;
    packet->y = 540;
    broadcastPacket(packet);
}
```

**Feature 2: Power-ups**
```cpp
// GameServer.cpp

void GameServer::spawnPowerUp(float x, float y) {
    auto entity = _registry.spawnEntity();
    
    _registry.addComponent<TransformComponent>(entity, TransformComponent{x, y});
    _registry.addComponent<PowerUpComponent>(entity, PowerUpComponent{PowerUpType::TRIPLE_SHOT});
    
    auto packet = std::make_shared<SpawnEntityPacket>();
    packet->entityId = entity;
    packet->entityType = EntityType::POWERUP;
    packet->x = x;
    packet->y = y;
    broadcastPacket(packet);
}

void GameServer::onPlayerCollectPowerUp(Entity player, Entity powerup) {
    auto& powerupComp = _registry.getComponent<PowerUpComponent>(powerup);
    auto& shooterComp = _registry.getComponent<ShooterComponent>(player);
    
    switch (powerupComp.type) {
        case PowerUpType::TRIPLE_SHOT:
            shooterComp.bulletCount = 3;
            shooterComp.powerUpDuration = 10.0f;  // 10 seconds
            break;
            
        case PowerUpType::RAPID_FIRE:
            shooterComp.shootCooldown = 0.1f;  // 10 shots/sec
            shooterComp.powerUpDuration = 8.0f;
            break;
    }
    
    _registry.killEntity(powerup);
}
```

---

## ✅ Checklist Vendredi soir (18h)

- [ ] **Optimisations:**
  - [ ] Profiling fait
  - [ ] Hotspots optimisés
  - [ ] Broadcast rate limité (20Hz)
  - [ ] Spatial hash pour collisions

- [ ] **Balancing:**
  - [ ] GameConfig créé
  - [ ] Sweet spot trouvé (vague 8-12)
  - [ ] Testé avec 4 joueurs

- [ ] **Bugs fixes:**
  - [ ] Bullets collisions OK
  - [ ] Score synchronisé
  - [ ] Enemies spawn correctement

- [ ] **Polish:**
  - [ ] Respawn system
  - [ ] Power-ups (optionnel)
  - [ ] Gameplay fun!

---

# 📅 SAMEDI - Tests finaux (4h)

## 🎯 TÂCHE SAMEDI 1: Gameplay testing (4h)

**1.1 - Session de test complète (10h - 14h)**

```bash
# Inviter Dev A, C, D pour test ensemble

# Test 1: 4 joueurs, 15 minutes
./r-type_server &
./r-type_client &  # Dev A
./r-type_client &  # Dev B (toi)
./r-type_client &  # Dev C
./r-type_client &  # Dev D

# Jouer 15 minutes, noter:
# - Fun factor (1-10)
# - Bugs trouvés
# - Suggestions

# Test 2: Stress test (10 clients)
for i in {1..10}; do
    ./r-type_client --auto-play &
done

# Observer:
# - Serveur stable?
# - Framerate OK?
# - Pas de crash?

# Test 3: Edge cases
# - Tous les joueurs meurent en même temps
# - 100+ enemies à l'écran
# - Tous tirent en même temps

# Fix critiques immédiatement
```

---

## ✅ Checklist Samedi

- [ ] **Tests gameplay:**
  - [ ] 15 min avec 4 joueurs
  - [ ] Gameplay fluide et fun
  - [ ] Pas de bugs critiques

- [ ] **Stress tests:**
  - [ ] 10 clients simultanés OK
  - [ ] Serveur stable
  - [ ] Performance acceptable

---

# 📅 DIMANCHE - Final prep (2h)

## 🎯 TÂCHE DIMANCHE: Validation finale (2h)

**1.1 - Run complet (11h - 13h)**

```bash
# Clean build
rm -rf build
mkdir build && cd build
cmake ..
make -j4

# Test démo Track #2
cd ..
./demo_track2.sh

# Vérifier gameplay pendant la démo:
# ✅ Enemies spawns
# ✅ Bullets working
# ✅ Collisions OK
# ✅ Score updates
# ✅ Multi-players sync

# Si UN seul ❌ → FIX!
```

---

## 🎉 DIMANCHE 13h - READY!

**Dev B, ton GameServer est le cœur du jeu! 🚀**

**Ton impact:**
- GameServer authoritative ✅
- Multi-clients synchronisés ✅
- Gameplay fun et balancé ✅
- Performance optimale ✅

**Score Track #2: ~75/100** 🏆

---

# 🎓 CONCLUSION - DEV B GAME LOGIC

## Résumé semaine

**Lundi-Mardi:** GameServer création (8h)
- GameServer.hpp/cpp
- Integration avec Registry
- Tests headless

**Mercredi:** Client sync (5h)
- applyGameState()
- Interpolation
- Tests multi-clients

**Jeudi-Vendredi:** Polish (10h)
- Optimisations performance
- Balancing gameplay
- Bugs fixes
- Features (respawn, power-ups)

**Samedi:** Tests finaux (4h)
- Gameplay testing
- Stress tests
- Edge cases

**Dimanche:** Validation (2h)
- Run complet
- Démo check

**Total: 29h sur 5 jours**

---

## Impact Projet

**Avant:** RTypeGame mélangé client/server → Impossible multijoueur authoritative

**Après:** GameServer pure logic → Server authoritative, clients légers ✅

**Contribution Track #2:**
- Multi-instance server possible (GameServer instances)
- Synchronization base (GameStatePacket)
- Gameplay stable et fun

**Bravo Dev B! Sans toi, pas de jeu multijoueur! 🎮**

**Impact:** C'est LE jour critique. Si Mercredi marche, le projet est sauvé. Le reste de la semaine sera juste du polish.
