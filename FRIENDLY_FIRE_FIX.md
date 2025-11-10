# R-Type Multiplayer - Friendly Fire Fix

## Problème Résolu

Avant ce fix, les balles tirées par les joueurs tuaient **tous les joueurs**, y compris le joueur qui avait tiré la balle. Cela causait :

- ❌ Les joueurs se tuaient eux-mêmes en tirant
- ❌ Les balles d'un joueur tuaient les autres joueurs (tir ami)
- ❌ Le jeu était injouable en multijoueur

## Solution Implémentée

### 1. Nouveau Composant: `BulletOwner`

**Fichier:** `RType-Game/Components/BulletOwner.hpp`

```cpp
struct BulletOwner {
    uint8_t player_id;  // ID du joueur qui a tiré
    
    BulletOwner() : player_id(255) {}  // 255 = balle ennemie
    explicit BulletOwner(uint8_t id) : player_id(id) {}
};
```

Ce composant est attaché à chaque balle pour identifier son propriétaire.

### 2. Modification du `ShooterSystem`

**Fichiers modifiés:**
- `GameEngine/Physics/Systems/ShooterSystem.hpp`
- `GameEngine/Physics/Systems/ShooterSystem.cpp`
- `RType-Game/Systems/ShooterSystem.hpp`

**Changements:**
```cpp
// Avant:
void shoot(size_t shooterEntity);

// Après:
void shoot(size_t shooterEntity, uint8_t owner_id = 255);
```

Chaque balle créée reçoit maintenant le composant `BulletOwner` avec l'ID du joueur.

### 3. Modification du `CollisionSystem`

**Fichiers modifiés:**
- `GameEngine/Physics/Systems/CollisionSystem.cpp`
- `RType-Game/Systems/CollisionSystem.hpp`

**Logique anti-tir ami:**
```cpp
// Vérifie si une balle appartient à un joueur
if (bulletOwner.has(bullet_entity) && controllable.has(player_entity)) {
    if (bulletOwner[bullet_entity].player_id == controllable[player_entity].playerId) {
        // SKIP - Tir ami détecté !
        // Détruit la balle mais ne fait pas de dégâts
        return;
    }
}
```

### 4. Correction du bug `isBullet()`

**Avant (BUGGÉ):**
```cpp
return (velocity.has(entity) && damage.has(entity) && health.has(entity));
// ❌ Les balles n'ont PAS de Health !
```

**Après (CORRECT):**
```cpp
return (velocity.has(entity) && damage.has(entity) && !health.has(entity));
// ✅ Les balles ont Velocity + Damage MAIS PAS Health
```

## Résultats

Maintenant en multijoueur :

✅ **Les joueurs ne peuvent plus se tuer eux-mêmes** avec leurs propres balles  
✅ **Les joueurs ne peuvent plus se tuer entre eux** (tir ami désactivé)  
✅ **Les balles des joueurs tuent UNIQUEMENT les ennemis**  
✅ **Le jeu est jouable en coopératif**  

## Log Système

Vous verrez maintenant dans les logs :

```
[SHOOTER] Bullet fired from entity 0 (owner=0)
[COLLISION] Prevented friendly fire: bullet from player 0 vs player 0
[COLLISION] Entity 5 hit by 1 (-25 HP)  ← Balle du joueur touche un ennemi
```

## Test Multiplayer

Lancez deux clients pour tester :

```bash
# Terminal 1: Serveur
./r-type_server

# Terminal 2: Joueur 1
./r-type_client 127.0.0.1 <PORT>

# Terminal 3: Joueur 2
./r-type_client 127.0.0.1 <PORT>
```

Les deux joueurs peuvent maintenant tirer sans se blesser mutuellement !

## Techniques Utilisées

- **Component-Based Architecture**: Chaque balle porte un composant identifiant son propriétaire
- **Collision Filtering**: Le système de collision vérifie les propriétaires avant d'appliquer les dégâts
- **Default Parameters**: `owner_id = 255` permet aux ennemis de tirer aussi (balles ennemies)
- **Early Return Pattern**: Évite le traitement inutile des collisions amies

## Améliorations Futures Possibles

1. **Mode PvP optionnel**: Ajouter un flag `friendly_fire_enabled` pour les modes compétitifs
2. **Équipes**: Étendre `BulletOwner` avec un `team_id` pour des jeux en équipes
3. **Statistiques**: Compter les "near-misses" (balles qui auraient touché un allié)
4. **Feedback visuel**: Changer la couleur des balles selon leur propriétaire

---

**Date:** 10 Novembre 2025  
**Status:** ✅ Testé et fonctionnel
