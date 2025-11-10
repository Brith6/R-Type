# 🎮 R-Type - Mode Multijoueur Synchronisé

Ce guide explique comment lancer plusieurs clients R-Type qui partagent le même état de jeu (ennemis, projectiles, etc.).

## 🚀 Lancement rapide

### 1. Démarrer le serveur

Dans un terminal :
```bash
./r-type_server
```

Le serveur affichera son port (par exemple `34523`).

### 2. Lancer les clients

Dans **deux terminaux différents**, lancez :

**Terminal 1 (Client 1) :**
```bash
./r-type_client 127.0.0.1 34523
```

**Terminal 2 (Client 2) :**
```bash
./r-type_client 127.0.0.1 34523
```

> ⚠️ Remplacez `34523` par le port affiché par le serveur.

## 🎯 Comment ça fonctionne

### Synchronisation du jeu
- **Le serveur** gère l'état autoritaire du jeu :
  - Position de tous les joueurs
  - Spawn des ennemis
  - Projectiles
  - Collisions et dégâts
  - Score

- **Les clients** :
  - Envoient leurs inputs (mouvements, tirs) au serveur
  - Reçoivent l'état complet du jeu 60 fois par seconde
  - Affichent exactement le même état

### Gameplay synchronisé
✅ Les **deux joueurs voient les mêmes ennemis**  
✅ Si un joueur tue un ennemi, **il disparaît pour les deux**  
✅ Les **projectiles sont partagés**  
✅ Les **collisions sont gérées côté serveur**  
✅ Le **score est commun**

## 🎮 Contrôles

### Menu
- **↑/↓** ou **Z/S** : Naviguer
- **Enter** : Sélectionner

### Jeu
- **↑↓←→** ou **ZQSD** : Déplacer le vaisseau
- **Space** ou **Clic Gauche** : Tirer
- **Escape** : Retour au menu

## 🔧 Architecture technique

```
Serveur (r-type_server)
    ├─ GameServer (logique du jeu)
    ├─ ServerRoom (communication UDP)
    └─ Envoie GameStatePacket (60 FPS)
           │
           ├───> Client 1 (r-type_client)
           │      └─ Affiche l'état reçu
           │
           └───> Client 2 (r-type_client)
                  └─ Affiche l'état reçu
```

### Paquets réseau
- **InputPacket** : Client → Serveur (inputs du joueur)
- **GameStatePacket** : Serveur → Clients (état complet du jeu)
- **PingPacket/PongPacket** : Maintien de la connexion

## 📊 Avantages du mode synchronisé

1. **État cohérent** : Tous les joueurs voient exactement la même chose
2. **Anti-triche** : Le serveur valide toutes les actions
3. **Autorité serveur** : Pas de désynchronisation possible
4. **Latence gérée** : Le serveur envoie l'état au rythme du jeu

## 🐛 Dépannage

### Le client ne se connecte pas
- Vérifiez que le serveur est lancé
- Vérifiez le port affiché par le serveur
- Essayez `127.0.0.1` au lieu de `localhost`

### Les clients se déconnectent
- Le serveur timeout après 15s sans heartbeat
- Vérifiez votre connexion réseau

### Les ennemis n'apparaissent pas
- Attendez que 2 joueurs soient connectés
- Le serveur attend le nombre minimum de joueurs avant de démarrer

## 🔮 Améliorations futures possibles

- [ ] Interpolation côté client pour des mouvements plus fluides
- [ ] Prédiction client pour réduire la latence perçue
- [ ] Réconciliation serveur pour corriger les divergences
- [ ] Support de plus de 2 joueurs simultanés
- [ ] Reconnexion automatique en cas de déconnexion

---

**Bon jeu ! 🚀**
