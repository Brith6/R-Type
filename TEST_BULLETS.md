# Test de Synchronisation des Projectiles

## Ce qui a été corrigé

### Problème identifié
- ❌ Le serveur marquait TOUS les non-joueurs comme `type=1` (Enemy)
- ❌ Les bullets étaient donc marquées comme ennemis
- ❌ Le client ne rendait pas les projectiles (type 2 ignoré)

### Solution appliquée
1. **Serveur (`Networking/server/ServerRoom.cpp`)** :
   - Détecte maintenant les projectiles par: `has Damage + health==0`
   - Assigne `type=2` aux bullets
   
2. **Client (`RType-Game/Packets/RTypeGame.cpp`)** :
   - Rend maintenant les entités de type 2 avec le sprite `bullet_1.png`

### Code recompilé
✅ Les deux fichiers ont été modifiés et recompilés avec succès

## Procédure de test

### 1. Ouvrir 3 terminaux

#### Terminal 1 - Serveur
```bash
cd /home/dblmoriba/tek3_project/G-CPP-500-COT-5-1-rtype-2
./r-type_server
```

**Attendez le message** : `Server is waiting for connections...`

#### Terminal 2 - Client 1
```bash
cd /home/dblmoriba/tek3_project/G-CPP-500-COT-5-1-rtype-2
./r-type_graphical_client
```

#### Terminal 3 - Client 2
```bash
cd /home/dblmoriba/tek3_project/G-CPP-500-COT-5-1-rtype-2
./r-type_graphical_client
```

### 2. Démarrer le jeu

1. **Sur CHAQUE client** : Appuyez sur **Enter** dans le menu pour démarrer
2. Le jeu démarre quand 2 joueurs sont connectés

### 3. Test des bullets

#### Test 1 : Tir simple
1. **Client 1** : Cliquez avec la souris pour tirer
2. **Vérifiez sur Client 1** : Le bullet apparaît ✅
3. **Vérifiez sur Client 2** : Le MÊME bullet doit apparaître ✅

#### Test 2 : Collision
1. **Client 1** : Tirez sur un ennemi
2. **Vérifiez sur Client 1** : L'ennemi perd de la vie (HP -25)
3. **Vérifiez sur Client 2** : Le MÊME ennemi doit perdre de la vie ✅

#### Test 3 : Friendly fire (ne devrait PAS marcher)
1. **Client 1** : Tirez vers votre propre vaisseau
2. **Vérifiez** : Le bullet doit traverser ou disparaître (pas de dégâts) ✅

### 4. Logs à vérifier

#### Dans le terminal du serveur
Cherchez des lignes comme :
```
[SERVER_TX] Entity 25 type=2 pos=(200,300) hp=0
```
- ⚠️ **type=2** = Projectile (✅ correct)
- ⚠️ **hp=0** = Pas de vie (normal pour un bullet)

Si vous voyez `type=1` pour des bullets, **le serveur n'a pas été recompilé correctement**

#### Dans les terminaux des clients
Cherchez :
```
[CLIENT] Added projectile sprite to entity 7
[CLIENT] Updated entity 7 (srvId=25) pos=(200,300) hp=0
```

Si vous ne voyez AUCUN message "[CLIENT] Added projectile sprite", c'est que :
- Soit le serveur n'envoie pas type=2
- Soit le client n'a pas été recompilé

## Résultats attendus

### ✅ Succès
- Les bullets apparaissent sur **LES DEUX** clients simultanément
- Les collisions sont synchronisées (même HP sur les deux clients)
- Les bullets disparaissent après avoir touché un ennemi

### ❌ Échec
Si les bullets n'apparaissent toujours pas sur le deuxième client :
1. Vérifiez que vous utilisez les **nouveaux exécutables** (recompilés)
2. Envoyez les logs du serveur montrant les `[SERVER_TX]` avec les types
3. Envoyez les logs d'un client montrant les messages `[CLIENT]`

## Notes importantes

- Le fichier `Assets/Textures/Bullet/bullet_1.png` doit exister
- Les bullets ont une taille de 16x16 pixels
- Les bullets se déplacent à 800 unités/seconde vers la droite
- Le friendly fire est désactivé (vous ne pouvez pas vous tirer dessus)
