# Test de Visibilité Multijoueur

## 🎯 Objectif
Les deux joueurs peuvent maintenant se voir mutuellement :
- **Ton vaisseau** : Affiché en clair (lumineux)
- **L'autre joueur** : Affiché avec une teinte différente (bleuâtre et semi-transparent)

## 🔧 Modifications apportées

### 1. Serveur (`ServerRoom.cpp`)
- Envoie maintenant le `playerId` dans chaque `EntitySnapshot`
- Pour les joueurs (type=0), le `playerId` est extrait du composant `Controllable`

### 2. Client (`RTypeGame.cpp`)
- Reçoit et stocke son propre `playerId` via le `LoginResponsePacket`
- Compare le `playerId` de chaque entité joueur avec le sien
- Applique un rendu différent :
  - **Mon joueur** : `tint = {255, 255, 255, 255}` (blanc, opaque)
  - **Autre joueur** : `tint = {150, 150, 200, 200}` (bleuâtre, semi-transparent)

## 🧪 Procédure de test

### 1. Lancer le serveur
```bash
cd /home/dblmoriba/tek3_project/G-CPP-500-COT-5-1-rtype-2
./r-type_server
```

**Attendez** : `Server is waiting for connections...`

### 2. Lancer Client 1
```bash
# Terminal 2
./r-type_graphical_client
```

**Observez dans le terminal du Client 1** :
```
[CLIENT] Received player ID: 0
```

### 3. Lancer Client 2
```bash
# Terminal 3
./r-type_graphical_client
```

**Observez dans le terminal du Client 2** :
```
[CLIENT] Received player ID: 1
```

### 4. Démarrer la partie
- **Sur chaque client** : Appuyez sur `Enter` dans le menu
- Le jeu démarre quand 2 joueurs sont connectés

### 5. Tests de visibilité

#### Test 1 : Voir mon propre vaisseau
- **Client 1** : Vous devriez voir VOTRE vaisseau en **blanc lumineux**
- **Client 2** : Vous devriez voir VOTRE vaisseau en **blanc lumineux**

#### Test 2 : Voir l'autre joueur
- **Client 1** : Vous devriez voir le vaisseau du joueur 2 avec une **teinte bleuâtre** et **semi-transparent**
- **Client 2** : Vous devriez voir le vaisseau du joueur 1 avec une **teinte bleuâtre** et **semi-transparent**

#### Test 3 : Mouvements synchronisés
- **Client 1** : Déplacez votre vaisseau (flèches ou WASD)
- **Client 2** : Vous devriez voir le vaisseau bleuâtre bouger en même temps

#### Test 4 : Tirs visibles des deux côtés
- **Client 1** : Cliquez avec la souris pour tirer
- **Client 2** : Vous devriez voir les bullets apparaître depuis le vaisseau bleuâtre

## 📊 Logs à vérifier

### Serveur
```
[SERVER_TX] Entity 0 type=0 playerId=0 pos=(225,1080) hp=100
[SERVER_TX] Entity 1 type=0 playerId=1 pos=(759,423) hp=100
[SERVER_TX] Entity 8 type=1 playerId=255 pos=(0,343) hp=50
```
- ✅ `type=0` = Joueur
- ✅ `playerId=0` ou `playerId=1` = ID du joueur
- ✅ `playerId=255` = Pas de joueur (ennemi, projectile)

### Client 1 (playerId=0)
```
[CLIENT] Received player ID: 0
[CLIENT] Added MY player sprite (ID 0) to entity 0
[CLIENT] Added OTHER player sprite (ID 1) to entity 1
[CLIENT] Added enemy sprite to entity 3
```

### Client 2 (playerId=1)
```
[CLIENT] Received player ID: 1
[CLIENT] Added OTHER player sprite (ID 0) to entity 0
[CLIENT] Added MY player sprite (ID 1) to entity 1
[CLIENT] Added enemy sprite to entity 3
```

## ✅ Résultats attendus

### Succès
- [x] Chaque client voit **son propre vaisseau en clair**
- [x] Chaque client voit **l'autre joueur avec une teinte différente**
- [x] Les mouvements de l'autre joueur sont **synchronisés en temps réel**
- [x] Les tirs de l'autre joueur sont **visibles** sur mon écran
- [x] Les deux joueurs voient **les mêmes ennemis** (même position, même HP)

### Échec
Si vous ne voyez pas l'autre joueur :
1. Vérifiez les logs du serveur : les deux entités avec `type=0` doivent apparaître
2. Vérifiez les logs du client : `[CLIENT] Received player ID: X` doit s'afficher
3. Vérifiez que les deux clients ont des IDs différents (0 et 1)

## 🎨 Personnalisation

Si tu veux changer la teinte de l'autre joueur, modifie dans `RTypeGame.cpp` ligne ~390 :

```cpp
// Autre joueur actuel : bleuâtre semi-transparent
drawable.tint = {150, 150, 200, 200};

// Exemples d'autres teintes :
// Rougeâtre : {255, 150, 150, 200}
// Verdâtre : {150, 255, 150, 200}
// Jaune : {255, 255, 150, 200}
// Grisé : {180, 180, 180, 200}
```

## 🐛 Debug

Si ça ne marche pas comme prévu, lance avec les logs :
```bash
./r-type_server 2>&1 | grep "SERVER_TX.*type=0"
./r-type_graphical_client 2>&1 | grep "CLIENT.*player"
```

Cela filtrera uniquement les logs des joueurs pour voir ce qui se passe.
