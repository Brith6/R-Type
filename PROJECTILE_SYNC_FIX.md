# Fix: Synchronisation des Projectiles et Collisions Réseau

## Problème Identifié
Les projectiles (bullets) n'étaient pas synchronisés entre les clients :
- Les bullets tirés par un joueur n'apparaissaient pas sur l'autre client
- Les collisions avec les ennemis ne se synchronisaient pas entre les clients
- Le serveur marquait tous les non-joueurs comme type 1 (Enemy), incluant les bullets

## Solution Implémentée

### 1. Détection des Projectiles Côté Serveur
**Fichier**: `Networking/server/ServerRoom.cpp`

Ajout d'une logique de typage d'entités précise :
```cpp
// Determine entity type:
// 0 = Player (has Controllable)
// 1 = Enemy (has health > 0 and no Controllable)
// 2 = Projectile (has damage but no health component or health = 0)
if (controls.get_ptr(i)) {
    snap.type = 0;  // Player
} else {
    auto dmg = damages.get_ptr(i);
    if (dmg && snap.health == 0) {
        snap.type = 2;  // Projectile (has damage and no HP)
    } else {
        snap.type = 1;  // Enemy
    }
}
```

**Logique de détection**:
- **Type 0 (Player)**: Entité avec composant `Controllable`
- **Type 1 (Enemy)**: Entité avec `Health` > 0 mais sans `Controllable`
- **Type 2 (Projectile)**: Entité avec composant `Damage` mais `Health` = 0 (les bullets n'ont pas de composant Health)

### 2. Affichage des Projectiles Côté Client
**Fichier**: `RType-Game/Packets/RTypeGame.cpp`

Ajout du rendu des projectiles dans `applyGameState()` :
```cpp
// Si c'est une nouvelle entité projectile, ajouter le sprite de bullet
if (isNewEntity && snap.type == 2) {  // type 2 = projectile
    component::Drawable drawable;
    drawable.texturePath = "Assets/Textures/Bullet/bullet_1.png";
    drawable.tint = {255, 255, 255, 255};
    drawable.visible = true;
    drawable.layer = 2;
    drawable.hasTextureRect = true;
    drawable.textureRect.x = 0;
    drawable.textureRect.y = 0;
    drawable.textureRect.width = 16;
    drawable.textureRect.height = 16;
    drawable.isAnimated = false;
    drawable.originX = 0.f;
    drawable.originY = 0.f;
    drawable.flipHorizontal = false;
    drawable.flipVertical = false;
    _client_registry.emplace_component<component::Drawable>(localEntity, drawable);
    std::cout << "[CLIENT] Added projectile sprite to entity " << localEntity << std::endl;
}
```

## Architecture de Synchronisation

### Flux de Données
```
Client 1                    Server                     Client 2
   |                          |                           |
   |-- INPUT (shoot=1) ------>|                           |
   |                          |                           |
   |                     [ShooterSystem]                  |
   |                     Creates bullet entity            |
   |                     with Damage component            |
   |                          |                           |
   |<-- GAME_STATE (type=2) --|-- GAME_STATE (type=2) -->|
   |    (bullet position)     |    (bullet position)     |
   |                          |                           |
   [Renders bullet]      [Physics/Collision]      [Renders bullet]
   |                          |                           |
   |                    [Bullet hits enemy]               |
   |                    Enemy health -= 25                |
   |                          |                           |
   |<-- GAME_STATE ------------|-- GAME_STATE ----------->|
   |    (enemy health = 25)   |    (enemy health = 25)   |
   |    (bullet removed)      |    (bullet removed)      |
```

### Types d'Entités
| Type | Nom        | Composants                          | Sprite                              |
|------|------------|-------------------------------------|-------------------------------------|
| 0    | Player     | Position, Velocity, Health, Controllable | `Assets/Textures/Ship/ship_1.png`   |
| 1    | Enemy      | Position, Velocity, Health, Damage  | `Assets/Textures/Enemy/enemy_1.png` |
| 2    | Projectile | Position, Velocity, Damage, BulletOwner | `Assets/Textures/Bullet/bullet_1.png` |

## Composants Serveur

### ShooterSystem
Crée les bullets sans composant Health :
```cpp
void shoot(std::size_t shooterEntity, uint8_t owner_id = 255) {
    std::size_t bullet = _r.spawn_entity();
    _r.emplace_component<Position>(bullet, Position{pos->x + 50.f, pos->y});
    _r.emplace_component<Velocity>(bullet, Velocity{800.f, 0.f});
    _r.emplace_component<Damage>(bullet, Damage{25});
    _r.emplace_component<BulletOwner>(bullet, BulletOwner{owner_id});
}
```

### CollisionSystem
Détecte les collisions et prévient le friendly fire :
```cpp
// Check for friendly fire (bullet owner vs player)
auto bulletOwnerB = bulletOwners.get_ptr(j);
auto playerA = controllables.get_ptr(i);

if (bulletOwnerB && playerA) {
    if (bulletOwnerB->player_id == playerA->playerId) {
        // Skip collision - friendly fire prevention
        continue;
    }
}
```

## Comportement Attendu

### Avant le Fix
❌ Joueur 1 tire → bullet visible uniquement sur Client 1  
❌ Joueur 1 touche un ennemi → ennemi ne meurt pas sur Client 2  
❌ Les deux clients voient des ennemis différents (positions désynchronisées)

### Après le Fix
✅ Joueur 1 tire → bullet visible sur TOUS les clients  
✅ Joueur 1 touche un ennemi → ennemi perd de la vie sur TOUS les clients  
✅ Quand un ennemi meurt → il disparaît sur TOUS les clients  
✅ Les collisions sont calculées côté serveur (authoritative)  
✅ Les sprites des bullets s'affichent correctement

## Test de Validation

### Commandes de Test
```bash
# Terminal 1 - Server
./r-type_server

# Terminal 2 - Client 1
./r-type_graphical_client

# Terminal 3 - Client 2
./r-type_graphical_client
```

### Points à Vérifier
1. ✅ Les deux clients voient le menu
2. ✅ Appuyer sur Enter lance le jeu sur les deux clients
3. ✅ Les deux joueurs sont visibles sur les deux écrans
4. ✅ Un joueur bouge → visible sur l'autre client
5. ✅ Un joueur tire (clic souris) → bullet visible sur les DEUX clients
6. ✅ Bullet touche un ennemi → ennemi perd de la vie sur les DEUX clients
7. ✅ Ennemi meurt → disparaît des DEUX clients
8. ✅ Nouveaux ennemis apparaissent aux mêmes positions sur les deux clients

## Logs de Débogage

### Serveur
```
[SHOOTER] Bullet fired from entity 2 (owner=0)
[SERVER_TX] Entity 6 type=2 pos=(250,300) hp=0
[COLLISION] Entity 4 hit by 6 (-25 HP)
[COLLISION] Enemy 4 destroyed
```

### Client
```
[CLIENT] Created local entity 6 for server id 6
[CLIENT] Added projectile sprite to entity 6
[CLIENT] Updated entity 6 (srvId=6) pos=(250,300) hp=0
[CLIENT] Removed local entity 6 for missing server id 6
```

## Conclusion

La synchronisation des projectiles fonctionne maintenant correctement :
- **Serveur authoritative**: Toutes les collisions sont calculées côté serveur
- **Clients en sync**: Les deux clients affichent le même état de jeu
- **Prevention friendly fire**: Les joueurs ne peuvent pas se tirer dessus
- **Performance optimale**: Bullets envoyées à ~60 FPS via UDP

## Fichiers Modifiés
1. `Networking/server/ServerRoom.cpp` - Typage d'entités amélioré
2. `RType-Game/Packets/RTypeGame.cpp` - Rendu des projectiles

## Prochaines Améliorations Possibles
- [ ] Interpolation de position pour les bullets (smooth rendering)
- [ ] Prédiction côté client pour réduire la latence perçue
- [ ] Différents types de projectiles (laser, missile, etc.)
- [ ] Effets visuels lors des collisions (explosions)
- [ ] Sons synchronisés pour les tirs et explosions
