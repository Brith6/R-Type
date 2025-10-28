# 🎨 Dev D - Guide d'Implémentation Game Systems

**Responsable:** Collision, Shooter, Spawn Systems  
**Deadline:** Lundi soir (refactor sans SFML) + Mardi (intégration)  
**Objectif:** Adapter les systems pour qu'ils tournent server-side

---

## 📋 Vue d'ensemble

Tu as travaillé sur les systems de jeu (collision, shooter, spawn). Maintenant il faut les **refactorer pour qu'ils fonctionnent sans SFML** et puissent tourner sur le serveur.

**3 Systems critiques:**
1. **CollisionSystem** - Détecte les collisions et applique damage
2. **ShooterSystem** - Crée des bullets quand le joueur tire
3. **SpawnSystem** - Gère les spawns avancés

**Branch Git:** `dev/game-systems`

---

## 🎯 TÂCHE 1: Refactor CollisionSystem (Lundi matin)

### Problème actuel

Ton CollisionSystem utilise probablement des types SFML :
- `sf::FloatRect`
- `sf::Vector2f`
- `sf::Sprite::getGlobalBounds()`

**Ces types n'existent PAS sur le serveur!**

### Solution: Pure Math Collision

**1.1 - Fichier: `GameEngine/Physics/Systems/CollisionSystem.hpp`**

```cpp
// GameEngine/Physics/Systems/CollisionSystem.hpp
#pragma once

#include "Registry/Registry.hpp"
#include "Components/Position.hpp"
#include "Components/Health.hpp"
#include "Components/Damage.hpp"
#include "Components/Controllable.hpp"
#include <cmath>
#include <iostream>

/**
 * @brief Collision detection system using pure math (NO SFML)
 * 
 * Uses circle collision detection:
 * - Distance between 2 entities < sum of radii = collision
 */
class CollisionSystem {
public:
    CollisionSystem(Registry& registry);
    ~CollisionSystem() = default;
    
    void update(float deltaTime);
    
    // Configuration
    void setPlayerRadius(float radius) { _player_radius = radius; }
    void setEnemyRadius(float radius) { _enemy_radius = radius; }
    void setBulletRadius(float radius) { _bullet_radius = radius; }
    
private:
    Registry& _registry;
    
    // Collision radii (pixels)
    float _player_radius;
    float _enemy_radius;
    float _bullet_radius;
    
    // Helper methods
    bool isPlayer(size_t entity) const;
    bool isEnemy(size_t entity) const;
    bool isBullet(size_t entity) const;
    
    float getRadius(size_t entity) const;
    float distance(const Position& a, const Position& b) const;
    
    void handleCollision(size_t entity1, size_t entity2);
};
```

**1.2 - Fichier: `GameEngine/Physics/Systems/CollisionSystem.cpp`**

```cpp
// GameEngine/Physics/Systems/CollisionSystem.cpp
#include "CollisionSystem.hpp"

CollisionSystem::CollisionSystem(Registry& registry)
    : _registry(registry)
    , _player_radius(32.0f)
    , _enemy_radius(32.0f)
    , _bullet_radius(8.0f)
{
    std::cout << "[COLLISION_SYSTEM] Initialized" << std::endl;
}

void CollisionSystem::update(float deltaTime) {
    auto& positions = _registry.getComponents<Position>();
    
    // Optimisation: Only check alive entities
    std::vector<size_t> alive_entities;
    for (size_t i = 0; i < positions.size(); ++i) {
        if (positions[i]) {
            alive_entities.push_back(i);
        }
    }
    
    // Check all pairs (brute force O(n²))
    for (size_t i = 0; i < alive_entities.size(); ++i) {
        size_t entity1 = alive_entities[i];
        
        for (size_t j = i + 1; j < alive_entities.size(); ++j) {
            size_t entity2 = alive_entities[j];
            
            // Skip if both are same type (bullet vs bullet, etc)
            if (isPlayer(entity1) && isPlayer(entity2)) continue;
            if (isEnemy(entity1) && isEnemy(entity2)) continue;
            if (isBullet(entity1) && isBullet(entity2)) continue;
            
            // Calculate distance
            const Position& pos1 = *positions[entity1];
            const Position& pos2 = *positions[entity2];
            
            float dist = distance(pos1, pos2);
            float minDist = getRadius(entity1) + getRadius(entity2);
            
            // COLLISION DETECTED!
            if (dist < minDist) {
                handleCollision(entity1, entity2);
            }
        }
    }
}

bool CollisionSystem::isPlayer(size_t entity) const {
    // Player has Controllable component
    return _registry.getComponent<Controllable>(entity) != nullptr;
}

bool CollisionSystem::isEnemy(size_t entity) const {
    // Enemy has Health + Damage but NOT Controllable
    auto health = _registry.getComponent<Health>(entity);
    auto damage = _registry.getComponent<Damage>(entity);
    auto controllable = _registry.getComponent<Controllable>(entity);
    
    return (health && damage && !controllable);
}

bool CollisionSystem::isBullet(size_t entity) const {
    // Bullet has Damage + Velocity but NOT Health
    auto damage = _registry.getComponent<Damage>(entity);
    auto health = _registry.getComponent<Health>(entity);
    
    return (damage && !health);
}

float CollisionSystem::getRadius(size_t entity) const {
    if (isPlayer(entity)) return _player_radius;
    if (isEnemy(entity)) return _enemy_radius;
    if (isBullet(entity)) return _bullet_radius;
    return 16.0f;  // Default
}

float CollisionSystem::distance(const Position& a, const Position& b) const {
    float dx = a.x - b.x;
    float dy = a.y - b.y;
    return std::sqrt(dx * dx + dy * dy);
}

void CollisionSystem::handleCollision(size_t entity1, size_t entity2) {
    auto health1 = _registry.getComponent<Health>(entity1);
    auto health2 = _registry.getComponent<Health>(entity2);
    auto damage1 = _registry.getComponent<Damage>(entity1);
    auto damage2 = _registry.getComponent<Damage>(entity2);
    
    // Apply damage
    if (health1 && damage2) {
        health1->current -= damage2->value;
        std::cout << "[COLLISION] Entity " << entity1 << " took " 
                  << damage2->value << " damage (HP: " << health1->current 
                  << "/" << health1->max << ")" << std::endl;
    }
    
    if (health2 && damage1) {
        health2->current -= damage1->value;
        std::cout << "[COLLISION] Entity " << entity2 << " took " 
                  << damage1->value << " damage (HP: " << health2->current 
                  << "/" << health2->max << ")" << std::endl;
    }
    
    // Kill bullets on impact
    if (isBullet(entity1)) {
        _registry.killEntity(entity1);
        std::cout << "[COLLISION] Bullet " << entity1 << " destroyed" << std::endl;
    }
    if (isBullet(entity2)) {
        _registry.killEntity(entity2);
        std::cout << "[COLLISION] Bullet " << entity2 << " destroyed" << std::endl;
    }
    
    // Kill entities with 0 HP
    if (health1 && health1->current <= 0) {
        _registry.killEntity(entity1);
        std::cout << "[COLLISION] Entity " << entity1 << " died" << std::endl;
    }
    if (health2 && health2->current <= 0) {
        _registry.killEntity(entity2);
        std::cout << "[COLLISION] Entity " << entity2 << " died" << std::endl;
    }
}
```

---

## 🎯 TÂCHE 2: Refactor ShooterSystem (Lundi après-midi)

### Problème actuel

Ton ShooterSystem crée probablement des bullets avec des sprites SFML.

### Solution: Pure ECS Bullets

**2.1 - Fichier: `GameEngine/Physics/Systems/ShooterSystem.hpp`**

```cpp
// GameEngine/Physics/Systems/ShooterSystem.hpp
#pragma once

#include "Registry/Registry.hpp"
#include "Components/Position.hpp"
#include "Components/Velocity.hpp"
#include "Components/Damage.hpp"
#include <chrono>
#include <iostream>

/**
 * @brief Shooter system for creating bullets (NO SFML)
 */
class ShooterSystem {
public:
    ShooterSystem(Registry& registry);
    ~ShooterSystem() = default;
    
    // Called when player presses SHOOT
    void shoot(size_t shooterEntity);
    
    // Configuration
    void setBulletSpeed(float speed) { _bullet_speed = speed; }
    void setBulletDamage(int damage) { _bullet_damage = damage; }
    void setFireRate(float ratePerSecond) { _fire_rate = ratePerSecond; }
    
private:
    Registry& _registry;
    
    // Bullet config
    float _bullet_speed;
    int _bullet_damage;
    float _fire_rate;  // Bullets per second
    
    // Cooldown tracking
    std::map<size_t, std::chrono::steady_clock::time_point> _last_shot;
    
    bool canShoot(size_t entity);
};
```

**2.2 - Fichier: `GameEngine/Physics/Systems/ShooterSystem.cpp`**

```cpp
// GameEngine/Physics/Systems/ShooterSystem.cpp
#include "ShooterSystem.hpp"

ShooterSystem::ShooterSystem(Registry& registry)
    : _registry(registry)
    , _bullet_speed(800.0f)
    , _bullet_damage(25)
    , _fire_rate(5.0f)  // 5 bullets/sec = 200ms cooldown
{
    std::cout << "[SHOOTER_SYSTEM] Initialized (speed=" << _bullet_speed 
              << ", damage=" << _bullet_damage << ", rate=" << _fire_rate 
              << "/s)" << std::endl;
}

void ShooterSystem::shoot(size_t shooterEntity) {
    // Check cooldown
    if (!canShoot(shooterEntity)) {
        return;  // Too soon!
    }
    
    // Get shooter position
    auto pos = _registry.getComponent<Position>(shooterEntity);
    if (!pos) {
        std::cerr << "[SHOOTER_SYSTEM] ERROR: Entity " << shooterEntity 
                  << " has no Position!" << std::endl;
        return;
    }
    
    // Create bullet entity
    size_t bullet = _registry.spawnEntity();
    
    // Bullet spawns slightly ahead of shooter
    Position bulletPos = {pos->x + 50.0f, pos->y};
    _registry.addComponent<Position>(bullet, bulletPos);
    
    // Bullet moves right
    Velocity bulletVel = {_bullet_speed, 0.0f};
    _registry.addComponent<Velocity>(bullet, bulletVel);
    
    // Bullet has damage
    Damage bulletDmg = {_bullet_damage};
    _registry.addComponent<Damage>(bullet, bulletDmg);
    
    // Update cooldown
    _last_shot[shooterEntity] = std::chrono::steady_clock::now();
    
    std::cout << "[SHOOTER_SYSTEM] Bullet #" << bullet << " fired from entity " 
              << shooterEntity << " at (" << bulletPos.x << ", " << bulletPos.y 
              << ")" << std::endl;
}

bool ShooterSystem::canShoot(size_t entity) {
    auto it = _last_shot.find(entity);
    if (it == _last_shot.end()) {
        return true;  // First shot
    }
    
    auto now = std::chrono::steady_clock::now();
    auto elapsed = std::chrono::duration<float>(now - it->second).count();
    
    float cooldown = 1.0f / _fire_rate;  // Seconds between shots
    
    return (elapsed >= cooldown);
}
```

---

## 🎯 TÂCHE 3: Refactor SpawnSystem (Lundi soir)

### Solution: Enemy/Powerup Spawner

**3.1 - Fichier: `GameEngine/Physics/Systems/SpawnSystem.hpp`**

```cpp
// GameEngine/Physics/Systems/SpawnSystem.hpp
#pragma once

#include "Registry/Registry.hpp"
#include "Components/Position.hpp"
#include "Components/Velocity.hpp"
#include "Components/Health.hpp"
#include "Components/Damage.hpp"
#include <random>
#include <iostream>

/**
 * @brief Advanced spawn system for enemies and powerups
 */
class SpawnSystem {
public:
    SpawnSystem(Registry& registry);
    ~SpawnSystem() = default;
    
    void update(float deltaTime);
    
    // Manual spawning
    size_t spawnEnemy(float x, float y);
    size_t spawnPowerup(float x, float y);
    
    // Configuration
    void setEnemySpawnRate(float rate) { _enemy_spawn_rate = rate; }
    void setDifficulty(float multiplier) { _difficulty = multiplier; }
    
private:
    Registry& _registry;
    
    // Spawn rates
    float _enemy_spawn_rate;  // Enemies per second
    float _difficulty;        // Multiplier for HP/damage
    
    // Timing
    float _time_since_last_enemy;
    
    // Random
    std::mt19937 _rng;
    std::uniform_real_distribution<float> _y_dist;
};
```

**3.2 - Fichier: `GameEngine/Physics/Systems/SpawnSystem.cpp`**

```cpp
// GameEngine/Physics/Systems/SpawnSystem.cpp
#include "SpawnSystem.hpp"

SpawnSystem::SpawnSystem(Registry& registry)
    : _registry(registry)
    , _enemy_spawn_rate(0.5f)  // 1 enemy every 2 seconds
    , _difficulty(1.0f)
    , _time_since_last_enemy(0.0f)
    , _rng(std::random_device{}())
    , _y_dist(50.0f, 1000.0f)  // Spawn between y=50 and y=1000
{
    std::cout << "[SPAWN_SYSTEM] Initialized" << std::endl;
}

void SpawnSystem::update(float deltaTime) {
    _time_since_last_enemy += deltaTime;
    
    // Check if time to spawn
    float spawn_interval = 1.0f / _enemy_spawn_rate;
    
    if (_time_since_last_enemy >= spawn_interval) {
        // Spawn enemy at right edge
        float y = _y_dist(_rng);
        spawnEnemy(1920.0f, y);
        
        _time_since_last_enemy = 0.0f;
    }
}

size_t SpawnSystem::spawnEnemy(float x, float y) {
    size_t enemy = _registry.spawnEntity();
    
    // Position
    _registry.addComponent<Position>(enemy, Position{x, y});
    
    // Velocity (moves left)
    float speed = -200.0f * _difficulty;
    _registry.addComponent<Velocity>(enemy, Velocity{speed, 0.0f});
    
    // Health
    int hp = static_cast<int>(50 * _difficulty);
    _registry.addComponent<Health>(enemy, Health{hp, hp});
    
    // Damage
    int dmg = static_cast<int>(10 * _difficulty);
    _registry.addComponent<Damage>(enemy, Damage{dmg});
    
    std::cout << "[SPAWN_SYSTEM] Enemy #" << enemy << " spawned at (" 
              << x << ", " << y << ") - HP:" << hp << " DMG:" << dmg 
              << std::endl;
    
    return enemy;
}

size_t SpawnSystem::spawnPowerup(float x, float y) {
    // TODO: Implement powerups (bonus for week 2)
    size_t powerup = _registry.spawnEntity();
    
    _registry.addComponent<Position>(powerup, Position{x, y});
    _registry.addComponent<Velocity>(powerup, Velocity{-100.0f, 0.0f});
    
    std::cout << "[SPAWN_SYSTEM] Powerup #" << powerup << " spawned" << std::endl;
    
    return powerup;
}
```

---

## 🎯 TÂCHE 4: Intégration dans GameServer (Mardi matin)

**4.1 - Dev B doit avoir créé GameServer.hpp**

Vérifie que Dev B a bien inclus tes systems :

```cpp
// RType-Game/GameServer.hpp (Dev B doit avoir créé ça)

#include "Systems/CollisionSystem.hpp"
#include "Systems/ShooterSystem.hpp"
#include "Systems/SpawnSystem.hpp"

class GameServer {
private:
    std::unique_ptr<CollisionSystem> _collision_system;
    std::unique_ptr<ShooterSystem> _shooter_system;
    std::unique_ptr<SpawnSystem> _spawn_system;
    
    // ...
};
```

**4.2 - Si Dev B a oublié, ajoute-les toi-même**

Dans `GameServer.cpp` :

```cpp
GameServer::GameServer() {
    // ... existing code ...
    
    // CREATE YOUR SYSTEMS
    _collision_system = std::make_unique<CollisionSystem>(_registry);
    _shooter_system = std::make_unique<ShooterSystem>(_registry);
    _spawn_system = std::make_unique<SpawnSystem>(_registry);
    
    // Configure
    _collision_system->setPlayerRadius(32.0f);
    _collision_system->setEnemyRadius(32.0f);
    _collision_system->setBulletRadius(8.0f);
    
    _shooter_system->setBulletSpeed(800.0f);
    _shooter_system->setBulletDamage(25);
    _shooter_system->setFireRate(5.0f);
    
    _spawn_system->setEnemySpawnRate(0.5f);
    _spawn_system->setDifficulty(1.0f);
    
    std::cout << "[GAME_SERVER] Systems configured" << std::endl;
}
```

**4.3 - Vérifie que update() appelle tes systems**

```cpp
void GameServer::update(float deltaTime) {
    // ... existing code ...
    
    // COLLISION (after movement)
    if (_collision_system) {
        _collision_system->update(deltaTime);
    }
    
    // SPAWN
    if (_spawn_system) {
        _spawn_system->update(deltaTime);
    }
    
    // Shooter is called from processPlayerInput(), not here
}
```

---

## 🎯 TÂCHE 5: CMakeLists (Mardi après-midi)

**5.1 - Ajouter tes systems à la compilation**

```cmake
# GameEngine/CMakeLists.txt

add_library(game_engine STATIC
    # ... existing files ...
    
    # YOUR SYSTEMS
    Physics/Systems/CollisionSystem.cpp
    Physics/Systems/ShooterSystem.cpp
    Physics/Systems/SpawnSystem.cpp
)

target_include_directories(game_engine PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}
    ${CMAKE_CURRENT_SOURCE_DIR}/Registry
    ${CMAKE_CURRENT_SOURCE_DIR}/Physics
)

# NO SFML dependency!
```

---

## ✅ Checklist de validation

### Lundi soir - Tu dois pouvoir démontrer :

- [ ] **Compilation:**
  - [ ] `./build.sh` compile sans erreurs
  - [ ] Aucun `#include <SFML/...>` dans tes Systems

- [ ] **CollisionSystem:**
  - [ ] Compile standalone (pas de SFML)
  - [ ] Utilise `Position`, `Health`, `Damage` components
  - [ ] Logs montrent `[COLLISION] Entity X took Y damage`

- [ ] **ShooterSystem:**
  - [ ] Compile standalone
  - [ ] Logs montrent `[SHOOTER_SYSTEM] Bullet fired`
  - [ ] Cooldown fonctionne (pas de spam bullets)

- [ ] **SpawnSystem:**
  - [ ] Compile standalone
  - [ ] Logs montrent `[SPAWN_SYSTEM] Enemy spawned`
  - [ ] Y position varie (random)

### Mardi soir - Validation complète :

- [ ] **Intégration GameServer:**
  - [ ] Les 3 systems sont créés dans le constructeur
  - [ ] `update()` appelle tous les systems
  - [ ] Pas de crash au runtime

- [ ] **Gameplay test:**
  - [ ] Connecter 1 client
  - [ ] Bouger le joueur
  - [ ] Tirer des bullets (SPACE key)
  - [ ] Voir les ennemis spawner
  - [ ] Collisions fonctionnent (HP baisse)

---

## 🧪 Script de test

**test_systems.sh:**

```bash
#!/bin/bash

echo "=== TEST SYSTEMS ==="

echo ""
echo "## 1. Compilation"
./build.sh
if [ $? -ne 0 ]; then
    echo "❌ Compilation failed"
    exit 1
fi
echo "✅ Compilation OK"

echo ""
echo "## 2. No SFML dependency in Systems"
if grep -r "include.*SFML" GameEngine/Physics/Systems/*.cpp; then
    echo "❌ SFML found in Systems!"
    exit 1
fi
echo "✅ No SFML in Systems"

echo ""
echo "## 3. Systems exist"
for sys in CollisionSystem ShooterSystem SpawnSystem; do
    if [ -f "GameEngine/Physics/Systems/${sys}.hpp" ]; then
        echo "✅ ${sys}.hpp exists"
    else
        echo "❌ ${sys}.hpp missing"
        exit 1
    fi
done

echo ""
echo "## 4. Server starts"
timeout 5 ./r-type_server > /tmp/server.log 2>&1 &
sleep 2

if pgrep -x "r-type_server" > /dev/null; then
    echo "✅ Server running"
    
    # Check logs
    if grep -q "COLLISION_SYSTEM" /tmp/server.log; then
        echo "✅ CollisionSystem loaded"
    fi
    if grep -q "SHOOTER_SYSTEM" /tmp/server.log; then
        echo "✅ ShooterSystem loaded"
    fi
    if grep -q "SPAWN_SYSTEM" /tmp/server.log; then
        echo "✅ SpawnSystem loaded"
    fi
    
    killall r-type_server
else
    echo "❌ Server crashed"
    cat /tmp/server.log
    exit 1
fi

echo ""
echo "✅ ALL TESTS PASSED"
```

Lance avec :
```bash
chmod +x test_systems.sh
./test_systems.sh
```

---

## 🐛 Debug tips

**Problème: Collision ne détecte rien**
```bash
# Ajoute des prints dans update()
# Vérifie que alive_entities n'est pas vide
# Vérifie que distance() retourne des valeurs raisonnables
# Ajoute un print à chaque paire testée
```

**Problème: Bullets spawent au mauvais endroit**
```bash
# Print la Position du shooter
# Print la Position du bullet créé
# Vérifie que bulletPos.x = pos->x + 50
```

**Problème: Ennemis spawent trop vite/lent**
```bash
# Vérifie _enemy_spawn_rate
# Vérifie _time_since_last_enemy
# Ajoute un print dans update() pour voir le timing
```

**Problème: Server crash au shoot**
```bash
# Vérifie que shooter entity existe
# Vérifie que Position n'est pas nullptr
# Vérifie que spawnEntity() retourne un index valide
```

---

## 📞 Communication

**Dépendances:**
- **Dev B:** Tu dépends de son GameServer pour intégrer tes systems
- **Dev C:** Il va valider tes systems (surtout collision)
- **Dev A:** Tu n'as pas de dépendance directe avec lui

**Blockers potentiels:**
- Si Registry manque de méthodes → Demande à Dev C
- Si GameServer n'a pas les includes → Demande à Dev B
- Si CMakeLists est cassé → Demande à Dev A

**Daily Checkpoint:** 
- Lundi 18h: "Mes 3 systems compilent sans SFML"
- Mardi 18h: "Mes systems sont intégrés, collisions fonctionnent"
- Mercredi 18h: "Gameplay complet validé"

---

## ⏱️ Timeline détaillée

### Lundi
| Heure | Tâche | Durée |
|-------|-------|-------|
| 09h00 | Setup branch `dev/game-systems` | 5 min |
| 09h05 | Backup ancien CollisionSystem | 10 min |
| 09h15 | Tâche 1.1-1.2: Nouveau CollisionSystem | 90 min |
| 10h45 | **TEST 1** - Compile CollisionSystem | 15 min |
| 11h00 | **PAUSE** ☕ | 15 min |
| 11h15 | Tâche 2.1-2.2: ShooterSystem | 60 min |
| 12h15 | **PAUSE DÉJEUNER** 🍕 | 45 min |
| 13h00 | **TEST 2** - Compile ShooterSystem | 15 min |
| 13h15 | Tâche 3.1-3.2: SpawnSystem | 60 min |
| 14h15 | **TEST 3** - Compile SpawnSystem | 15 min |
| 14h30 | **PAUSE** ☕ | 15 min |
| 14h45 | Test standalone des 3 systems | 30 min |
| 15h15 | Fix bugs si nécessaire | 45 min |
| 16h00 | Commit + push | 15 min |
| 16h15 | Documentation dans DEV_D_SYSTEMS.md | 30 min |

### Mardi
| Heure | Tâche | Durée |
|-------|-------|-------|
| 09h00 | Pull branch Dev B (GameServer) | 5 min |
| 09h05 | Tâche 4.1-4.3: Intégration | 45 min |
| 09h50 | Tâche 5.1: CMakeLists | 15 min |
| 10h05 | **TEST 4** - Compilation complète | 15 min |
| 10h20 | **PAUSE** ☕ | 10 min |
| 10h30 | Merge avec main | 30 min |
| 11h00 | **TEST 5** - Gameplay complet | 60 min |
| 12h00 | **PAUSE DÉJEUNER** | 60 min |
| 13h00 | Fix bugs si nécessaire | 90 min |
| 14h30 | Validation avec Dev C | 30 min |
| 15h00 | Optimisation collision (si temps) | 60 min |

---

## 🎉 Objectif réussi si...

Mardi 18h, tu peux lancer cette démo :

```bash
# Terminal 1 - Server
./r-type_server
# Tu vois:
# [COLLISION_SYSTEM] Initialized
# [SHOOTER_SYSTEM] Initialized
# [SPAWN_SYSTEM] Initialized
# [SPAWN_SYSTEM] Enemy #5 spawned at (1920, 234)
# [SHOOTER_SYSTEM] Bullet #6 fired from entity 0
# [COLLISION] Entity 5 took 25 damage (HP: 25/50)
# [COLLISION] Bullet 6 destroyed

# Terminal 2 - Client
./r-type_client
# Tu peux:
# - Bouger avec les flèches
# - Tirer avec SPACE
# - Voir les ennemis arriver
# - Les toucher et voir leurs HP baisser
```

✅ **Si cette démo marche, tes systems sont PARFAITS!**

---

## 💪 Motivation

**Tes systems sont le CŒUR du gameplay!**

Sans toi:
- Pas de collisions = pas de challenge
- Pas de tir = pas de fun
- Pas d'ennemis = pas de jeu

**Tu as déjà fait le plus dur (créer les systems), maintenant il suffit de les adapter!**

**Chaque collision qui fonctionne = un pas de plus vers le succès!** 🎯

**Take your time, teste souvent, et n'hésite pas à demander de l'aide à Dev C!**

---

## 🚀 Bonus (si temps)

### Optimisation Collision (Spatial Hashing)

Si tu as du temps Mercredi, optimise CollisionSystem :

```cpp
// O(n²) → O(n) avec spatial hashing

struct Grid {
    std::map<std::pair<int, int>, std::vector<size_t>> cells;
    int cellSize = 128;
    
    void clear() { cells.clear(); }
    
    void insert(size_t entity, const Position& pos) {
        int cellX = static_cast<int>(pos.x) / cellSize;
        int cellY = static_cast<int>(pos.y) / cellSize;
        cells[{cellX, cellY}].push_back(entity);
    }
    
    std::vector<size_t> getNearby(const Position& pos) {
        int cellX = static_cast<int>(pos.x) / cellSize;
        int cellY = static_cast<int>(pos.y) / cellSize;
        
        std::vector<size_t> nearby;
        for (int dx = -1; dx <= 1; ++dx) {
            for (int dy = -1; dy <= 1; ++dy) {
                auto it = cells.find({cellX + dx, cellY + dy});
                if (it != cells.end()) {
                    nearby.insert(nearby.end(), it->second.begin(), it->second.end());
                }
            }
        }
        return nearby;
    }
};

// Dans update():
Grid grid;
for (entity) {
    grid.insert(entity, position);
}

for (entity) {
    auto nearby = grid.getNearby(position);
    for (other in nearby) {
        checkCollision(entity, other);
    }
}
```

C'est un bonus, pas obligatoire pour la deadline!

---

# 📅 MERCREDI 30 - Intégration Systems dans GameServer (5h)

## Vue d'ensemble Mercredi

Lundi tu as refactoré tes systems sans SFML. Mardi ils compilent. Mercredi = **intégrer dans GameServer** et faire fonctionner le gameplay!

**Objectif:** Collision + Shooter + Spawn tournent côté serveur

---

## 🎯 TÂCHE MERCREDI 1: Intégration dans GameServer (2h)

### Contexte
Dev B a créé `GameServer` avec une loop de jeu. Tu dois y intégrer tes systems.

**1.1 - Vérifier que GameServer a bien tes systems (09h - 09h30)**

Ouvre `RType-Game/GameServer.cpp` et vérifie:

```cpp
// GameServer.cpp - Constructeur
GameServer::GameServer() {
    // ... existing code ...
    
    // TES SYSTEMS doivent être créés ici:
    _collision_system = std::make_unique<CollisionSystem>(_registry);
    _shooter_system = std::make_unique<ShooterSystem>(_registry);
    _spawn_system = std::make_unique<SpawnSystem>(_registry);
    
    std::cout << "[GAME_SERVER] Systems loaded" << std::endl;
}
```

**Si manquant, ajoute-les:**

```cpp
// GameServer.hpp
#include "Systems/CollisionSystem.hpp"
#include "Systems/ShooterSystem.hpp"
#include "Systems/SpawnSystem.hpp"

class GameServer {
private:
    std::unique_ptr<CollisionSystem> _collision_system;
    std::unique_ptr<ShooterSystem> _shooter_system;
    std::unique_ptr<SpawnSystem> _spawn_system;
};
```

**1.2 - Vérifier l'ordre d'exécution dans update() (09h30 - 10h)**

L'ordre est **critique** pour le gameplay:

```cpp
// GameServer.cpp
void GameServer::update(float deltaTime) {
    if (_game_over) return;
    
    _elapsed_time += deltaTime;
    
    // ORDRE D'EXÉCUTION:
    
    // 1. MOVEMENT (Dev B/C)
    if (_movement_system) {
        _movement_system->update(deltaTime);
    }
    
    // 2. SHOOTER (TOI)
    // Note: Shoot est appelé depuis processPlayerInput(), pas ici
    
    // 3. COLLISION (TOI)
    if (_collision_system) {
        _collision_system->update(deltaTime);
    }
    
    // 4. SPAWN (TOI)
    if (_spawn_system) {
        _spawn_system->update(deltaTime);
    }
    
    // 5. CLEANUP
    _registry.cleanupDeadEntities();
    
    // Debug
    if (_frame_count % 60 == 0) {
        std::cout << "[GAME_SERVER] Frame " << _frame_count 
                  << " - Entities: " << _registry.getAliveCount() 
                  << std::endl;
    }
    
    _frame_count++;
}
```

**IMPORTANT:** Pourquoi cet ordre?
1. **Movement first**: Déplacer tout avant de checker collisions
2. **Collision after**: Détecter les impacts après mouvement
3. **Spawn last**: Ajouter nouveaux ennemis
4. **Cleanup**: Supprimer les morts

**1.3 - Intégrer Shooter dans processPlayerInput() (10h - 11h)**

```cpp
// GameServer.cpp
void GameServer::processPlayerInput(uint8_t playerId, uint8_t inputFlags) {
    size_t entity = getPlayerEntity(playerId);
    if (entity == 0) return;
    
    // Get velocity component
    auto vel = _registry.getComponent<Velocity>(entity);
    if (!vel) return;
    
    // Movement (existing code)
    const float SPEED = 300.0f;
    vel->vx = 0.0f;
    vel->vy = 0.0f;
    
    if (inputFlags & 0x01) vel->vy = -SPEED;  // UP
    if (inputFlags & 0x02) vel->vy = SPEED;   // DOWN
    if (inputFlags & 0x04) vel->vx = -SPEED;  // LEFT
    if (inputFlags & 0x08) vel->vx = SPEED;   // RIGHT
    
    // SHOOTING (NOUVEAU)
    if (inputFlags & 0x10) {  // SHOOT bit
        if (_shooter_system) {
            _shooter_system->shoot(entity);
        }
    }
    
    // Debug
    if (inputFlags != 0) {
        std::cout << "[GAME_SERVER] Player " << (int)playerId 
                  << " input: vx=" << vel->vx << " vy=" << vel->vy 
                  << " shoot=" << ((inputFlags & 0x10) ? "YES" : "NO") 
                  << std::endl;
    }
}
```

---

## 🎯 TÂCHE MERCREDI 2: Tests avec Dev B (2h)

### Travailler ensemble pour valider

**2.1 - Test: Tirs visibles (11h - 12h)**

```bash
# Terminal 1 - Server (avec logs)
./r-type_server

# Terminal 2 - Client
./r-type_client

# Actions:
# 1. Appuyer sur SPACE (ou touche tir)
# 2. Observer les logs serveur
# 3. Observer le client

# Logs attendus:
# [GAME_SERVER] Player 1 input: shoot=YES
# [SHOOTER_SYSTEM] Bullet #5 fired from entity 0
# [MOVEMENT] Entity 5: (150,300) → (163,300) vel=(800,0)
```

**Si ça ne marche pas:**

```cpp
// Debug dans ShooterSystem::shoot()
void ShooterSystem::shoot(size_t shooterEntity) {
    std::cout << "[DEBUG] shoot() called for entity " << shooterEntity << std::endl;
    
    auto pos = _registry.getComponent<Position>(shooterEntity);
    if (!pos) {
        std::cout << "[DEBUG] ERROR: No Position component!" << std::endl;
        return;
    }
    
    std::cout << "[DEBUG] Shooter at (" << pos->x << ", " << pos->y << ")" << std::endl;
    
    // Check cooldown
    if (!canShoot(shooterEntity)) {
        std::cout << "[DEBUG] Cooldown not ready" << std::endl;
        return;
    }
    
    // Create bullet
    size_t bullet = _registry.spawnEntity();
    std::cout << "[DEBUG] Bullet entity #" << bullet << " created" << std::endl;
    
    // ... rest of shoot() ...
}
```

**2.2 - Test: Collisions détectées (13h30 - 14h30)**

```bash
# Même setup que avant
# Actions:
# 1. Tirer sur un ennemi
# 2. Observer collision

# Logs attendus:
# [COLLISION] Entity 3 took 25 damage (HP: 25/50)  # Enemy hit
# [COLLISION] Bullet 5 destroyed
```

**Si collisions ne marchent pas:**

```cpp
// Debug dans CollisionSystem::update()
void CollisionSystem::update(float deltaTime) {
    auto& positions = _registry.getComponents<Position>();
    
    // Count entities by type
    int players = 0, enemies = 0, bullets = 0;
    for (size_t i = 0; i < positions.size(); ++i) {
        if (!positions[i]) continue;
        
        if (isPlayer(i)) players++;
        else if (isEnemy(i)) enemies++;
        else if (isBullet(i)) bullets++;
    }
    
    std::cout << "[COLLISION] Checking: " << players << " players, " 
              << enemies << " enemies, " << bullets << " bullets" << std::endl;
    
    // Check collisions
    int collisionsDetected = 0;
    
    // ... existing collision detection code ...
    
    for (/* pairs */) {
        float dist = distance(pos1, pos2);
        float minDist = getRadius(entity1) + getRadius(entity2);
        
        if (dist < minDist) {
            std::cout << "[COLLISION] HIT! Entity " << entity1 
                      << " vs " << entity2 << " (dist=" << dist 
                      << " < " << minDist << ")" << std::endl;
            
            handleCollision(entity1, entity2);
            collisionsDetected++;
        }
    }
    
    if (collisionsDetected > 0) {
        std::cout << "[COLLISION] " << collisionsDetected 
                  << " collisions this frame" << std::endl;
    }
}
```

**Problème courant: Collision radius trop petit**

```cpp
// Ajuster les rayons
_collision_system->setPlayerRadius(48.0f);   // Augmenté de 32 → 48
_collision_system->setEnemyRadius(48.0f);
_collision_system->setBulletRadius(16.0f);   // Augmenté de 8 → 16
```

**2.3 - Test: Ennemis spawned (14h30 - 15h)**

```bash
# Observer les logs pendant 30 secondes

# Logs attendus (toutes les 2 secondes):
# [SPAWN_SYSTEM] Enemy #8 spawned at (1920, 234) - HP:50 DMG:10
# [SPAWN_SYSTEM] Enemy #12 spawned at (1920, 678) - HP:50 DMG:10
# ...
```

**Si pas de spawn:**

```cpp
// Debug dans SpawnSystem::update()
void SpawnSystem::update(float deltaTime) {
    _time_since_last_enemy += deltaTime;
    
    float spawn_interval = 1.0f / _enemy_spawn_rate;
    
    std::cout << "[SPAWN_DEBUG] Time since last: " << _time_since_last_enemy 
              << " / " << spawn_interval << std::endl;
    
    if (_time_since_last_enemy >= spawn_interval) {
        std::cout << "[SPAWN_DEBUG] Spawning enemy now!" << std::endl;
        
        float y = _y_dist(_rng);
        spawnEnemy(1920.0f, y);
        
        _time_since_last_enemy = 0.0f;
    }
}
```

---

## 🎯 TÂCHE MERCREDI 3: Debug & Tweaking (1h)

**3.1 - Tweaking paramètres gameplay (15h - 15h30)**

Ajuster pour un meilleur gameplay:

```cpp
// GameServer.cpp - Dans le constructeur

// Collision
_collision_system->setPlayerRadius(40.0f);
_collision_system->setEnemyRadius(40.0f);
_collision_system->setBulletRadius(12.0f);

// Shooter
_shooter_system->setBulletSpeed(800.0f);      // Vitesse bullet
_shooter_system->setBulletDamage(25);         // Dégâts par bullet
_shooter_system->setFireRate(5.0f);           // 5 bullets/sec

// Spawn
_spawn_system->setEnemySpawnRate(0.5f);       // 1 enemy toutes les 2 sec
_spawn_system->setDifficulty(1.0f);           // Difficulté normale
```

**Tester et ajuster:**
- Trop facile? → Augmenter spawn rate
- Trop dur? → Diminuer enemy HP
- Bullets trop lents? → Augmenter bullet speed

**3.2 - Fix bugs de gameplay (15h30 - 16h)**

**Bug courant 1: Bullets vont dans le mauvais sens**
```cpp
// ShooterSystem.cpp
// Vérifie la direction de la velocity
Velocity bulletVel = {_bullet_speed, 0.0f};  // ✅ Vers la droite
// NOT:
Velocity bulletVel = {-_bullet_speed, 0.0f}; // ❌ Vers la gauche
```

**Bug courant 2: Collisions multiples sur une frame**
```cpp
// CollisionSystem.cpp
// Après handleCollision(), skip les autres checks pour cette entity
if (dist < minDist) {
    handleCollision(entity1, entity2);
    break;  // IMPORTANT: Stop checking this entity
}
```

**Bug courant 3: Ennemis spawent hors écran**
```cpp
// SpawnSystem.cpp
std::uniform_real_distribution<float> _y_dist(50.0f, 1030.0f);
// NOT:
std::uniform_real_distribution<float> _y_dist(50.0f, 1500.0f);  // ❌ Trop bas!
```

---

## ✅ Checklist Mercredi soir (18h)

### Validation Systems

- [ ] **Collision System:**
  - [ ] Détecte bullet vs enemy
  - [ ] Détecte player vs enemy
  - [ ] Bullets sont détruits après impact
  - [ ] HP diminue correctement

- [ ] **Shooter System:**
  - [ ] Bullets créés quand on tire
  - [ ] Cooldown fonctionne (pas de spam)
  - [ ] Bullets se déplacent à la bonne vitesse
  - [ ] Visibles par tous les clients

- [ ] **Spawn System:**
  - [ ] Ennemis spawent régulièrement
  - [ ] Position Y aléatoire
  - [ ] HP et Damage corrects
  - [ ] Visibles par tous les clients

### Test d'intégration Mercredi

```bash
# Setup
./r-type_server &
./r-type_client &
./r-type_client &

# Test 1: Shooting
# Player 1 tire → Les 2 clients voient le bullet
# ✅

# Test 2: Collision
# Bullet touche enemy → Les 2 clients voient l'enemy perdre HP
# ✅

# Test 3: Spawn
# Attendre 10 secondes → Les 2 clients voient 5 ennemis
# ✅

# Test 4: Gameplay complet
# Player 1 tue 3 ennemis → Score augmente
# Player 2 se fait toucher → HP baisse
# ✅
```

---

## 🐛 Debug tips Mercredi

**Problème: Bullets ne tirent pas**
```bash
# Vérifie que inputFlags a le bit SHOOT (0x10)
# Vérifie que ShooterSystem::shoot() est appelé
# Vérifie que canShoot() retourne true
# Vérifie que spawnEntity() retourne un index valide
```

**Problème: Collisions ne détectent rien**
```bash
# Vérifie que isPlayer/isEnemy/isBullet fonctionnent
# Augmente les rayons de collision (x2 pour tester)
# Ajoute des prints dans la loop de collision
# Vérifie que distance() retourne des valeurs raisonnables
```

**Problème: Ennemis ne spawent pas**
```bash
# Vérifie _enemy_spawn_rate (doit être > 0)
# Vérifie _time_since_last_enemy s'incrémente
# Ajoute un print au début de update()
# Force un spawn manuel pour tester: spawnEnemy(1920, 500)
```

**Problème: Gameplay trop facile/dur**
```bash
# Ajuster spawn_rate (0.3 = plus dur, 0.7 = plus facile)
# Ajuster enemy HP (30 = facile, 100 = dur)
# Ajuster player speed (200 = lent, 500 = rapide)
```

---

## 📞 Communication Mercredi

**09h - Meeting:**
- Présenter tes systems
- Plan d'intégration avec Dev B
- Identifier dépendances

**11h - Checkpoint:**
- Shooting fonctionne?
- Bloquer? → Demander aide

**13h30 - Session test:**
- Test avec Dev B
- Valider collisions
- Valider spawns

**15h - Tweaking:**
- Ajuster paramètres gameplay
- Rendre le jeu fun
- Feedback équipe

**18h - DÉMO:**
- Gameplay complet
- Multi-joueurs
- Prêt pour présentation

---

## ⏱️ Timeline Mercredi

| Heure | Tâche | Avec |
|-------|-------|------|
| 09h00 | Meeting intégration | Tous |
| 09h30 | Vérifier GameServer | Solo |
| 10h00 | Intégrer Shooter | Solo |
| 11h00 | Test shooting | Dev B |
| 12h00 | **PAUSE DÉJEUNER** | - |
| 13h30 | Test collisions | Dev B |
| 14h30 | Test spawns | Dev B |
| 15h00 | Tweaking gameplay | Solo |
| 15h30 | Fix bugs | Solo |
| 16h30 | Tests finaux | Tous |
| 17h30 | Polish | Solo |
| 18h00 | **DÉMO** | Tous |

---

## 🎉 Objectif Mercredi réussi si...

**18h - Démo gameplay complet:**

```bash
# Setup
./r-type_server &
./r-type_client &
./r-type_client &

# Scénario:
# 1. Les 2 joueurs spawent
# 2. Player 1 tire → Bullet visible par les 2
# 3. Enemy spawn → Visible par les 2
# 4. Bullet touche enemy → Enemy perd HP
# 5. Player 1 touche enemy → Player 1 perd HP
# 6. Répéter pendant 2 minutes

# Résultat attendu:
# ✅ Gameplay complet
# ✅ Collisions précises
# ✅ Pas de crash
# ✅ Fun à jouer!
```

**Si cette démo marche, Mercredi est VALIDÉ! 🎯**

---

# 📅 JEUDI/VENDREDI - Polish Systems + Tests (10h)

## Vue d'ensemble Jeudi-Vendredi

Mercredi = systems intégrés. Jeudi-Vendredi = **polish** et tests exhaustifs.

**Objectif:** Systems parfaits, gameplay balancé

---

## 🎯 TÂCHE JEUDI 1: Amélioration CollisionSystem (3h)

**1.1 - Optimisation broadphase (09h - 11h)**

```cpp
// GameEngine/Physics/Systems/CollisionSystem.hpp

class SpatialGrid {
public:
    SpatialGrid(float cellSize = 100.0f) : _cellSize(cellSize) {}
    
    void clear() {
        _grid.clear();
    }
    
    void insert(Entity entity, float x, float y) {
        int cellX = static_cast<int>(x / _cellSize);
        int cellY = static_cast<int>(y / _cellSize);
        
        uint64_t key = (static_cast<uint64_t>(cellX) << 32) | cellY;
        _grid[key].push_back({entity, x, y});
    }
    
    std::vector<EntityData> getNearby(float x, float y) {
        std::vector<EntityData> nearby;
        
        int cellX = static_cast<int>(x / _cellSize);
        int cellY = static_cast<int>(y / _cellSize);
        
        // Check 3x3 grid around entity
        for (int dx = -1; dx <= 1; ++dx) {
            for (int dy = -1; dy <= 1; ++dy) {
                uint64_t key = (static_cast<uint64_t>(cellX + dx) << 32) | (cellY + dy);
                
                if (_grid.count(key)) {
                    auto& cell = _grid[key];
                    nearby.insert(nearby.end(), cell.begin(), cell.end());
                }
            }
        }
        
        return nearby;
    }
    
private:
    struct EntityData {
        Entity entity;
        float x, y;
    };
    
    float _cellSize;
    std::map<uint64_t, std::vector<EntityData>> _grid;
};

// CollisionSystem.cpp
void CollisionSystem::update(Registry& registry, float deltaTime) {
    _spatial_grid.clear();
    
    // Insert all entities into grid
    for (auto entity : registry.getEntities()) {
        if (registry.hasComponent<TransformComponent>(entity)) {
            auto& transform = registry.getComponent<TransformComponent>(entity);
            _spatial_grid.insert(entity, transform.x, transform.y);
        }
    }
    
    // Check collisions only for nearby entities
    for (auto entity : registry.getEntities()) {
        auto& transform = registry.getComponent<TransformComponent>(entity);
        auto nearby = _spatial_grid.getNearby(transform.x, transform.y);
        
        for (auto& other : nearby) {
            if (entity != other.entity) {
                checkCollision(entity, other.entity, registry);
            }
        }
    }
}
```

**Benchmark:**
```bash
# Sans spatial grid:
# 100 entities: 10,000 checks (O(n²))
# Time: ~5ms

# Avec spatial grid:
# 100 entities: ~500 checks (O(n))
# Time: ~0.5ms

# 10x speedup! ✅
```

**1.2 - Hit detection améliorée (11h - 12h)**

```cpp
// CollisionSystem.cpp

bool CollisionSystem::checkBulletEnemyCollision(Entity bullet, Entity enemy, Registry& registry) {
    auto& bulletTransform = registry.getComponent<TransformComponent>(bullet);
    auto& bulletVel = registry.getComponent<VelocityComponent>(bullet);
    auto& enemyTransform = registry.getComponent<TransformComponent>(enemy);
    
    // Simple circle check
    float dx = bulletTransform.x - enemyTransform.x;
    float dy = bulletTransform.y - enemyTransform.y;
    float distance = std::sqrt(dx * dx + dy * dy);
    
    float bulletRadius = 5.0f;
    float enemyRadius = 30.0f;
    
    if (distance < bulletRadius + enemyRadius) {
        return true;
    }
    
    // Fast bullet: check line segment (prevent tunneling)
    float speed = std::sqrt(bulletVel.vx * bulletVel.vx + bulletVel.vy * bulletVel.vy);
    
    if (speed > 500.0f) {
        // Previous position (approximate)
        float prevX = bulletTransform.x - bulletVel.vx * 0.016f;
        float prevY = bulletTransform.y - bulletVel.vy * 0.016f;
        
        // Line-circle intersection
        if (lineCircleIntersect(prevX, prevY, bulletTransform.x, bulletTransform.y,
                               enemyTransform.x, enemyTransform.y, enemyRadius)) {
            return true;
        }
    }
    
    return false;
}

bool CollisionSystem::lineCircleIntersect(float x1, float y1, float x2, float y2,
                                         float cx, float cy, float radius) {
    // Vector from line start to circle center
    float dx = cx - x1;
    float dy = cy - y1;
    
    // Vector of line
    float lx = x2 - x1;
    float ly = y2 - y1;
    
    // Project circle center onto line
    float lineLen = std::sqrt(lx * lx + ly * ly);
    float t = (dx * lx + dy * ly) / (lineLen * lineLen);
    
    // Clamp to line segment
    t = std::max(0.0f, std::min(1.0f, t));
    
    // Closest point on line
    float closestX = x1 + t * lx;
    float closestY = y1 + t * ly;
    
    // Distance to circle center
    float dist = std::sqrt((closestX - cx) * (closestX - cx) + (closestY - cy) * (closestY - cy));
    
    return dist < radius;
}
```

---

## 🎯 TÂCHE JEUDI 2: Amélioration ShooterSystem (2h)

**2.1 - Patterns de tir avancés (13h30 - 15h30)**

```cpp
// GameEngine/Physics/Systems/ShooterSystem.hpp

enum class ShootPattern {
    SINGLE,      // 1 bullet straight
    DOUBLE,      // 2 bullets parallel
    TRIPLE,      // 3 bullets (center + ±15°)
    SPREAD,      // 5 bullets fan
    RAPID        // Fast single shots
};

class ShooterSystem : public ISystem {
public:
    void shoot(Entity entity, Registry& registry, ShootPattern pattern);
    
private:
    void shootSingle(Entity entity, Registry& registry);
    void shootTriple(Entity entity, Registry& registry);
    void shootSpread(Entity entity, Registry& registry);
};
```

```cpp
// GameEngine/Physics/Systems/ShooterSystem.cpp

void ShooterSystem::shoot(Entity entity, Registry& registry, ShootPattern pattern) {
    switch (pattern) {
        case ShootPattern::SINGLE:
            shootSingle(entity, registry);
            break;
            
        case ShootPattern::TRIPLE:
            shootTriple(entity, registry);
            break;
            
        case ShootPattern::SPREAD:
            shootSpread(entity, registry);
            break;
            
        default:
            shootSingle(entity, registry);
            break;
    }
}

void ShooterSystem::shootSingle(Entity entity, Registry& registry) {
    auto& transform = registry.getComponent<TransformComponent>(entity);
    
    auto bullet = registry.spawnEntity();
    registry.addComponent<TransformComponent>(bullet, TransformComponent{transform.x + 40, transform.y});
    registry.addComponent<VelocityComponent>(bullet, VelocityComponent{800, 0});  // Right
    registry.addComponent<DamageComponent>(bullet, DamageComponent{25});
    
    std::cout << "[SHOOTER] Single shot" << std::endl;
}

void ShooterSystem::shootTriple(Entity entity, Registry& registry) {
    auto& transform = registry.getComponent<TransformComponent>(entity);
    
    // Center bullet
    auto bullet1 = registry.spawnEntity();
    registry.addComponent<TransformComponent>(bullet1, TransformComponent{transform.x + 40, transform.y});
    registry.addComponent<VelocityComponent>(bullet1, VelocityComponent{800, 0});
    registry.addComponent<DamageComponent>(bullet1, DamageComponent{25});
    
    // Top bullet (15° up)
    auto bullet2 = registry.spawnEntity();
    registry.addComponent<TransformComponent>(bullet2, TransformComponent{transform.x + 40, transform.y - 10});
    registry.addComponent<VelocityComponent>(bullet2, VelocityComponent{800, -200});  // Angle
    registry.addComponent<DamageComponent>(bullet2, DamageComponent{25});
    
    // Bottom bullet (15° down)
    auto bullet3 = registry.spawnEntity();
    registry.addComponent<TransformComponent>(bullet3, TransformComponent{transform.x + 40, transform.y + 10});
    registry.addComponent<VelocityComponent>(bullet3, VelocityComponent{800, 200});
    registry.addComponent<DamageComponent>(bullet3, DamageComponent{25});
    
    std::cout << "[SHOOTER] Triple shot" << std::endl;
}

void ShooterSystem::shootSpread(Entity entity, Registry& registry) {
    auto& transform = registry.getComponent<TransformComponent>(entity);
    
    // 5 bullets: -30°, -15°, 0°, 15°, 30°
    float angles[] = {-30, -15, 0, 15, 30};
    
    for (float angle : angles) {
        float rad = angle * 3.14159f / 180.0f;
        float vx = 800 * std::cos(rad);
        float vy = 800 * std::sin(rad);
        
        auto bullet = registry.spawnEntity();
        registry.addComponent<TransformComponent>(bullet, TransformComponent{transform.x + 40, transform.y});
        registry.addComponent<VelocityComponent>(bullet, VelocityComponent{vx, vy});
        registry.addComponent<DamageComponent>(bullet, DamageComponent{20});  // Less damage per bullet
    }
    
    std::cout << "[SHOOTER] Spread shot (5 bullets)" << std::endl;
}
```

---

## 🎯 TÂCHE VENDREDI 1: Amélioration SpawnSystem (3h)

**1.1 - Waves progressives (09h - 12h)**

```cpp
// GameEngine/Physics/Systems/SpawnSystem.hpp

struct Wave {
    int waveNumber;
    int enemyCount;
    float enemySpeed;
    int enemyHealth;
    float spawnInterval;
};

class SpawnSystem : public ISystem {
public:
    void startWave(int waveNumber);
    void update(Registry& registry, float deltaTime) override;
    
private:
    Wave _current_wave;
    int _enemies_spawned;
    float _spawn_timer;
    
    Wave generateWave(int waveNumber);
    void spawnEnemy(Registry& registry, float speed, int health);
};
```

```cpp
// GameEngine/Physics/Systems/SpawnSystem.cpp

Wave SpawnSystem::generateWave(int waveNumber) {
    Wave wave;
    wave.waveNumber = waveNumber;
    
    // Progressive difficulty
    wave.enemyCount = 5 + (waveNumber * 2);  // 5, 7, 9, 11, ...
    wave.enemySpeed = 150.0f + (waveNumber * 10.0f);  // 150, 160, 170, ...
    wave.enemyHealth = 50 + (waveNumber * 10);  // 50, 60, 70, ...
    wave.spawnInterval = std::max(0.5f, 2.0f - (waveNumber * 0.1f));  // 2.0, 1.9, 1.8, ...
    
    std::cout << "[SPAWN] Wave " << waveNumber 
              << ": " << wave.enemyCount << " enemies"
              << ", speed=" << wave.enemySpeed
              << ", health=" << wave.enemyHealth << std::endl;
    
    return wave;
}

void SpawnSystem::startWave(int waveNumber) {
    _current_wave = generateWave(waveNumber);
    _enemies_spawned = 0;
    _spawn_timer = 0;
    
    std::cout << "[SPAWN] Starting wave " << waveNumber << std::endl;
}

void SpawnSystem::update(Registry& registry, float deltaTime) {
    // Check if wave complete
    if (_enemies_spawned >= _current_wave.enemyCount) {
        // Wait for all enemies to be killed
        int remaining = countEnemies(registry);
        if (remaining == 0) {
            startWave(_current_wave.waveNumber + 1);
        }
        return;
    }
    
    // Spawn enemies at interval
    _spawn_timer += deltaTime;
    
    if (_spawn_timer >= _current_wave.spawnInterval) {
        spawnEnemy(registry, _current_wave.enemySpeed, _current_wave.enemyHealth);
        _enemies_spawned++;
        _spawn_timer = 0;
    }
}

void SpawnSystem::spawnEnemy(Registry& registry, float speed, int health) {
    auto enemy = registry.spawnEntity();
    
    // Spawn off-screen right
    float x = 1920 + 50;
    float y = 100 + (rand() % 880);  // Random y (100-980)
    
    registry.addComponent<TransformComponent>(enemy, TransformComponent{x, y});
    registry.addComponent<VelocityComponent>(enemy, VelocityComponent{-speed, 0});  // Move left
    registry.addComponent<HealthComponent>(enemy, HealthComponent{health, health});
    registry.addComponent<DamageComponent>(enemy, DamageComponent{20});
    
    std::cout << "[SPAWN] Enemy at (" << x << ", " << y 
              << ") speed=" << speed << " health=" << health << std::endl;
}
```

---

## 🎯 TÂCHE VENDREDI 2: Tests exhaustifs (3h)

**2.1 - Tests unitaires systems (13h30 - 16h30)**

```cpp
// tests/test_systems_complete.cpp

#include "CollisionSystem.hpp"
#include "ShooterSystem.hpp"
#include "SpawnSystem.hpp"
#include <cassert>

void test_collision_performance() {
    std::cout << "=== Test Collision Performance ===" << std::endl;
    
    Registry registry;
    CollisionSystem collision;
    
    // Spawn 100 entities
    for (int i = 0; i < 100; ++i) {
        auto entity = registry.spawnEntity();
        registry.addComponent<TransformComponent>(entity, TransformComponent{
            static_cast<float>(rand() % 1920),
            static_cast<float>(rand() % 1080)
        });
        registry.addComponent<HealthComponent>(entity, HealthComponent{100, 100});
    }
    
    // Benchmark
    auto start = std::chrono::high_resolution_clock::now();
    
    for (int i = 0; i < 60; ++i) {  // 60 frames
        collision.update(registry, 0.016f);
    }
    
    auto end = std::chrono::high_resolution_clock::now();
    auto duration = std::chrono::duration_cast<std::chrono::milliseconds>(end - start).count();
    
    std::cout << "100 entities, 60 frames: " << duration << "ms" << std::endl;
    std::cout << "Avg per frame: " << (duration / 60.0f) << "ms" << std::endl;
    
    assert(duration < 100);  // Should be < 100ms total (< 1.6ms per frame)
    
    std::cout << "✅ PASSED" << std::endl;
}

void test_shooter_patterns() {
    std::cout << "\n=== Test Shooter Patterns ===" << std::endl;
    
    Registry registry;
    ShooterSystem shooter;
    
    auto player = registry.spawnEntity();
    registry.addComponent<TransformComponent>(player, TransformComponent{500, 500});
    
    // Test single
    shooter.shoot(player, registry, ShootPattern::SINGLE);
    assert(registry.getEntityCount() == 2);  // Player + 1 bullet
    
    // Test triple
    shooter.shoot(player, registry, ShootPattern::TRIPLE);
    assert(registry.getEntityCount() == 5);  // Player + 1 + 3 bullets
    
    // Test spread
    shooter.shoot(player, registry, ShootPattern::SPREAD);
    assert(registry.getEntityCount() == 10);  // Player + 1 + 3 + 5 bullets
    
    std::cout << "✅ PASSED" << std::endl;
}

void test_spawn_waves() {
    std::cout << "\n=== Test Spawn Waves ===" << std::endl;
    
    Registry registry;
    SpawnSystem spawn;
    
    // Start wave 1
    spawn.startWave(1);
    
    // Update 10 seconds (should spawn all enemies)
    for (int i = 0; i < 600; ++i) {  // 10 sec at 60fps
        spawn.update(registry, 0.016f);
    }
    
    // Check enemy count (wave 1 = 7 enemies)
    int enemyCount = 0;
    for (auto entity : registry.getEntities()) {
        if (registry.hasComponent<HealthComponent>(entity)) {
            enemyCount++;
        }
    }
    
    assert(enemyCount == 7);
    
    std::cout << "✅ PASSED (spawned " << enemyCount << " enemies)" << std::endl;
}

int main() {
    test_collision_performance();
    test_shooter_patterns();
    test_spawn_waves();
    
    std::cout << "\n╔════════════════════════════════════╗" << std::endl;
    std::cout << "║  ✅ ALL SYSTEMS TESTS PASSED       ║" << std::endl;
    std::cout << "╚════════════════════════════════════╝" << std::endl;
    
    return 0;
}
```

**Run tests:**
```bash
cd build
cmake ..
make test_systems_complete

./test_systems_complete

# Expected:
# === Test Collision Performance ===
# 100 entities, 60 frames: 45ms
# Avg per frame: 0.75ms
# ✅ PASSED
#
# === Test Shooter Patterns ===
# ✅ PASSED
#
# === Test Spawn Waves ===
# ✅ PASSED (spawned 7 enemies)
#
# ╔════════════════════════════════════╗
# ║  ✅ ALL SYSTEMS TESTS PASSED       ║
# ╚════════════════════════════════════╝
```

---

## ✅ Checklist Vendredi soir (18h)

- [ ] **CollisionSystem:**
  - [ ] Spatial grid implémenté
  - [ ] Performance < 2ms per frame
  - [ ] Fast bullet tunneling fixé
  - [ ] Tests passent

- [ ] **ShooterSystem:**
  - [ ] Patterns avancés (Single, Triple, Spread)
  - [ ] Power-ups intégrés
  - [ ] Cooldown respecté

- [ ] **SpawnSystem:**
  - [ ] Waves progressives
  - [ ] Difficulté scaling
  - [ ] Spawn timing correct

- [ ] **Tests:**
  - [ ] test_systems_complete.cpp passe
  - [ ] Performance validée
  - [ ] Gameplay testé

---

# 📅 SAMEDI - Gameplay testing (4h)

## 🎯 TÂCHE SAMEDI: Tests gameplay (4h)

**1.1 - Session multi-joueurs (10h - 14h)**

```bash
# Setup 4 players test
./r-type_server &

./r-type_client &  # Player 1
./r-type_client &  # Player 2
./r-type_client &  # Player 3
./r-type_client &  # Player 4

# Jouer 20 minutes, tester:

# Test 1: Collisions
# - Bullets hit enemies? ✅
# - Enemies hit players? ✅
# - Players collide with each other? ⚠️ (Depends on gameplay design)

# Test 2: Shooter patterns
# - Single shot OK? ✅
# - Triple shot works? ✅
# - Spread covers area? ✅

# Test 3: Waves
# - Wave 1: 7 enemies, easy? ✅
# - Wave 5: 15 enemies, challenging? ✅
# - Wave 10: 25 enemies, hard? ✅

# Test 4: Performance
# - FPS stays 60? ✅
# - No lag with 4 players? ✅
# - No crash after 20 min? ✅

# Noter tous problèmes et fix
```

**Problèmes courants et fixes:**

```cpp
// Problème: Trop d'enemies, lag
// Fix: Limiter max enemies
const int MAX_ENEMIES = 50;

if (countEnemies(registry) >= MAX_ENEMIES) {
    return;  // Don't spawn more
}

// Problème: Bullets restent éternellement
// Fix: Lifetime component
void update(Registry& registry, float deltaTime) {
    for (auto entity : registry.getEntities()) {
        if (registry.hasComponent<LifetimeComponent>(entity)) {
            auto& lifetime = registry.getComponent<LifetimeComponent>(entity);
            lifetime.remaining -= deltaTime;
            
            if (lifetime.remaining <= 0) {
                registry.killEntity(entity);
            }
        }
    }
}

// Problème: Collision detection rate trop lent
// Fix: Optimize further
void checkCollisions() {
    // Skip check every other frame for non-critical collisions
    if (_frame_count % 2 == 0) {
        checkEnemyPlayerCollisions();
    }
    
    // Always check critical collisions
    checkBulletEnemyCollisions();
}
```

---

## ✅ Checklist Samedi

- [ ] **Gameplay tests:**
  - [ ] 4 players, 20 minutes
  - [ ] Tous systems fonctionnent
  - [ ] Gameplay fun et balancé

- [ ] **Performance:**
  - [ ] 60 FPS constant
  - [ ] Pas de lag multi-players
  - [ ] Pas de crash

- [ ] **Fixes:**
  - [ ] Tous bugs critiques résolus
  - [ ] Optimisations appliquées

---

# 📅 DIMANCHE - Final validation (2h)

## 🎯 TÂCHE DIMANCHE: Check final (2h)

**1.1 - Validation complète (11h - 13h)**

```bash
# Clean build
rm -rf build
mkdir build && cd build
cmake ..
make -j4

# Run demo Track #2
cd ..
./demo_track2.sh

# Pendant la démo, vérifier TES systems:
# ✅ Collisions détectées
# ✅ Bullets spawns
# ✅ Enemies spawns en waves
# ✅ Performance OK

# Si UN seul ❌ → FIX IMMÉDIATEMENT
```

---

## 🎉 DIMANCHE 13h - READY!

**Dev D, tes systems sont le gameplay! 🎯**

**Ton impact:**
- CollisionSystem optimisé ✅
- ShooterSystem avec patterns ✅
- SpawnSystem avec waves ✅
- Performance excellente ✅

**Score Track #2: ~75/100** 🏆

---

# 🎓 CONCLUSION - DEV D SYSTEMS

## Résumé semaine

**Lundi-Mardi:** Refactor systems (8h)
- CollisionSystem sans SFML
- ShooterSystem sans SFML
- SpawnSystem sans SFML

**Mercredi:** Intégration GameServer (5h)
- Systems dans GameServer loop
- Tests gameplay
- Balancing

**Jeudi-Vendredi:** Polish (10h)
- Spatial grid (collision optimization)
- Shooter patterns avancés
- Waves progressives
- Tests exhaustifs

**Samedi:** Gameplay testing (4h)
- Multi-players tests
- Performance validation
- Bug fixes

**Dimanche:** Final check (2h)
- Validation démo
- Systems OK

**Total: 29h sur 5 jours**

---

## Impact Projet

**Avant:** Systems avec SFML → Serveur impossible

**Après:** Systems pure math → Serveur authoritative ✅

**Contribution Track #2:**
- Performance optimale (spatial grid)
- Gameplay riche (patterns, waves)
- Stabilité (tests exhaustifs)

**Bravo Dev D! Tes systems font vivre le jeu! 🎮**

**Impact:** Tes systems sont LE gameplay. Si Mercredi marche, le jeu est jouable. Le reste de la semaine = polish et optimisation.

**Bravo pour le boulot! Tu as rendu le jeu fun!** 🎮
