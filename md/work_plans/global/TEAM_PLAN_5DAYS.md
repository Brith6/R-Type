# 🚨 PLAN D'URGENCE - Track #2 Networking
## Deadline: Dimanche 2 Novembre 2025 (5 jours)

---

## 👥 Composition de l'Équipe

| Dev | Expertise | Disponible |
|-----|-----------|------------|
| **Dev A** | Packets + Build système | ✅ |
| **Dev B** | GUI + Game Logic (locale) | ✅ |
| **Dev C (TOI)** | Physics Systems | ✅ |
| **Dev D** | Collision + Shooter + Spawn | ✅ |

---

## 🎯 Objectif Réaliste : 50% Track (Validable)

Vu le temps limité (5 jours), on vise **les fondations critiques** :
- ✅ Multi-clients fonctionnel
- ✅ Sequence numbers
- ✅ Ping/Pong
- ✅ Game logic serveur (à refaire)
- ✅ Tests et démo

**Abandon temporaire :**
- ❌ Client-side prediction (trop complexe)
- ❌ Lag compensation (bonus)
- ❌ Delta compression (bonus)

---

## 📅 Planning 5 Jours (28 Oct → 2 Nov)

```
Lundi 28    : Setup + Analyse + Quick Wins critiques
Mardi 29    : Game Logic serveur + Multi-clients
Mercredi 30 : Intégration + Sync Client-Server
Jeudi 31    : Polish + Tests + Metrics UI
Vendredi 1  : Buffer + Debug + Doc
Samedi 2    : Répétition démo + Last fixes
Dimanche 3  : PRÉSENTATION
```

---

## 🔥 RÉPARTITION PAR DEV

### 👤 DEV A - Packets & Build (Expert Networking)
**Rôle :** Backbone réseau critique
**Temps total :** 20-25h sur 5 jours

#### LUNDI 28 (5h) - CRITIQUE
- [x] **Implémenter Sequence Numbers** (1h30)
  ```cpp
  // RTypeGame.cpp + ServerRoom.cpp
  // Code dans NETWORKING_QUICKFIX.md section 1
  ```
  - Ajouter `_inputSequence` dans RTypeGame
  - Implémenter incrémentation
  - Détection pertes côté serveur

- [x] **Fix Multi-clients Broadcast** (2h)
  ```cpp
  // ServerRoom.cpp
  // Remplacer _remote_endpoint par map<endpoint, ClientInfo>
  ```
  - Créer structure ClientInfo
  - Tracker tous les clients
  - Broadcast à tous dans Tx()

- [x] **Implémenter Ping/Pong** (1h30)
  ```cpp
  // Créer PingPacket.hpp + PongPacket.hpp
  // ClientRoom.cpp + ServerRoom.cpp
  ```
  - Créer packets PING/PONG
  - Enregistrer dans PacketsManager
  - Timer client 500ms
  - Réponse serveur immédiate

#### MARDI 29 (5h)
- [ ] **PacketsFactory : Ajouter packets manquants** (2h)
  - SPAWN_ENTITY packet
  - DESTROY_ENTITY packet
  - UPDATE_ENTITY packet (si besoin)
  - Enregistrer dans factory

- [ ] **Améliorer GameStatePacket** (2h)
  - Optimiser EntitySnapshot (réduire taille)
  - Ajouter frame number
  - Ajouter timestamp

- [ ] **Tests réseaux basiques** (1h)
  - Lancer 4 clients simultanés
  - Vérifier logs sequence numbers
  - Vérifier ping/pong
  - Documenter résultats

#### MERCREDI 30 (5h)
- [ ] **Intégration avec Game Logic** (3h)
  - Assister Dev B pour sync packets
  - Vérifier sérialisation entités
  - Debug problèmes réseau

- [ ] **Reliable messages (basique)** (2h)
  - Système ACK simple pour messages critiques
  - Retransmission sur timeout (optionnel)

#### JEUDI 31 (5h)
- [ ] **Compression/Chiffrement vérifié** (1h)
  - S'assurer que LZ4 fonctionne
  - Vérifier XOR actif

- [ ] **Tests de charge** (2h)
  - 2, 4, 8 clients simultanés
  - Mesurer packet loss
  - Documenter performances

- [ ] **Documentation technique** (2h)
  - Architecture réseau (diagramme)
  - Format des packets
  - Flow chart client-server

#### VENDREDI 1 (Buffer + Debug)
- [ ] **Buffer pour problèmes** (3-5h)
  - Aider les autres devs
  - Fix bugs réseau
  - Tests finaux

---

### 👤 DEV B - GUI & Game Logic (Refonte Serveur)
**Rôle :** Game Logic serveur (CRITIQUE - à refaire)
**Temps total :** 20-25h sur 5 jours

#### LUNDI 28 (5h) - ANALYSE
- [x] **Comprendre l'architecture actuelle** (2h)
  ```bash
  # Lire
  cat GameEngine/Registry/registry.hpp
  cat RType-Game/Packets/RTypeGame.cpp
  cat Networking/server/ServerRoom.cpp
  ```
  - Identifier pourquoi ça ne marche pas
  - Lister ce qui doit être refait
  - Planifier l'architecture

- [x] **Créer document "Game Logic Serveur"** (2h)
  - Flux : Input → Update → GameState
  - Systèmes nécessaires (Movement, Collision, Spawn)
  - Interaction avec Registry

- [x] **Setup environnement test** (1h)
  - Compiler le projet
  - Lancer serveur/client
  - Identifier les bugs

#### MARDI 29 (6h) - REFONTE CRITIQUE
- [ ] **Implémenter Game Loop Serveur** (3h)
  ```cpp
  // Dans ServerRoom.cpp ou nouveau GameServer.cpp
  class GameServer {
      void update(float deltaTime) {
          // 1. Traiter inputs reçus
          processInputs();
          
          // 2. Update physique
          _physicsSystem.update(_registry, deltaTime);
          
          // 3. Update collision (avec Dev D)
          _collisionSystem.update(_registry);
          
          // 4. Update shooter/spawn (avec Dev D)
          _shooterSystem.update(_registry, deltaTime);
          _spawnSystem.update(_registry, deltaTime);
          
          // 5. Créer GameState packet
          buildGameStatePacket();
      }
  };
  ```

- [ ] **System Movement Serveur** (2h)
  - Appliquer inputs joueurs
  - Mettre à jour positions
  - Validation (limites écran)

- [ ] **Intégrer avec Registry** (1h)
  - S'assurer que les entités sont trackées
  - Créer/Détruire entités proprement

#### MERCREDI 30 (5h) - INTÉGRATION
- [ ] **Synchronisation Client-Server** (3h)
  - Client envoie InputPacket
  - Serveur applique et répond GameStatePacket
  - Client affiche l'état reçu

- [ ] **Debug desync** (2h)
  - Logs détaillés
  - Vérifier positions entités
  - Fix bugs de synchronisation

#### JEUDI 31 (5h) - POLISH
- [ ] **Améliorer le gameplay** (2h)
  - Vitesses correctes
  - Spawns fonctionnels
  - Collisions précises

- [ ] **Tests multi-joueurs** (2h)
  - 2 joueurs qui se voient
  - Tirs qui fonctionnent
  - Ennemis visibles par tous

- [ ] **UI feedback** (1h)
  - Messages de connexion
  - Affichage des autres joueurs
  - Score/Health visible

#### VENDREDI 1 (Buffer)
- [ ] **Debug final** (3-5h)
  - Fix bugs critiques
  - Polish gameplay
  - Validation avec équipe

---

### 👤 DEV C (TOI) - Physics Systems
**Rôle :** Intégration physique + Coordination
**Temps total :** 20-25h sur 5 jours

#### LUNDI 28 (5h) - COORDINATION
- [x] **Analyse complète projet** (2h)
  - Lire toute la doc créée
  - Comprendre les problèmes
  - Planifier avec l'équipe

- [x] **Setup outils** (1h)
  - Tests automatiques
  - Scripts de build
  - Environnement dev

- [x] **Network Metrics UI** (2h)
  ```cpp
  // Dans RTypeGame.cpp render()
  void RTypeGame::render() {
      // ... rendu normal
      
      // Afficher metrics
      _backend->drawText(10, 10, "FPS: " + std::to_string((int)fps), {0,255,0,255});
      _backend->drawText(10, 30, "Ping: " + std::to_string((int)ping) + "ms", {255,255,0,255});
      _backend->drawText(10, 50, "Players: " + std::to_string(playerCount), {255,255,255,255});
  }
  ```

#### MARDI 29 (5h) - PHYSICS SERVEUR
- [ ] **Adapter Physics System pour serveur** (3h)
  ```cpp
  // GameEngine/Physics/Systems/PhysicsSystem.cpp
  // S'assurer que ça fonctionne côté serveur (headless)
  ```
  - Vérifier que physics marche sans GUI
  - Intégrer dans GameServer loop (avec Dev B)
  - Velocity, Movement, Bounds checking

- [ ] **Tests physics serveur** (2h)
  - Entité se déplace correctement
  - Limites écran respectées
  - Performances OK (60 FPS serveur)

#### MERCREDI 30 (5h) - INTÉGRATION
- [ ] **Intégration Client-Server Physics** (3h)
  - Vérifier que positions sont synchronisées
  - Debug différences client/serveur
  - Smooth movement

- [ ] **Système d'interpolation basique (optionnel)** (2h)
  ```cpp
  // Si temps disponible
  // Interpoler les positions entre deux GameStates
  Position lerp(Position a, Position b, float t) {
      return {a.x + (b.x - a.x) * t, a.y + (b.y - a.y) * t};
  }
  ```

#### JEUDI 31 (5h) - TESTS & DOC
- [ ] **Tests complets** (3h)
  - Lancer test_networking_track2.sh
  - Tests manuels multi-clients
  - Simuler lag (tc qdisc)
  - Documenter résultats

- [ ] **Documentation finale** (2h)
  - Architecture globale
  - Diagrammes
  - README pour évaluateurs

#### VENDREDI 1 (Buffer)
- [ ] **Coordination équipe** (3-5h)
  - Aider où c'est bloqué
  - Tests d'intégration
  - Répétition démo

---

### 👤 DEV D - Collision + Shooter + Spawn
**Rôle :** Game Systems serveur
**Temps total :** 20-25h sur 5 jours

#### LUNDI 28 (5h) - PRÉPARATION
- [x] **Analyser systèmes existants** (2h)
  ```bash
  cat GameEngine/Physics/Systems/CollisionSystem.cpp
  cat RType-Game/Components/Shooter.hpp
  cat RType-Game/Systems/SpawnSystem.cpp
  ```
  - Comprendre le code actuel
  - Identifier ce qui manque

- [x] **Lire doc networking** (2h)
  - NETWORKING_QUICKFIX.md
  - Comprendre packets
  - Comprendre flux client-server

- [x] **Tests locaux** (1h)
  - Vérifier que collision marche en local
  - Vérifier que shooter marche en local

#### MARDI 29 (6h) - SYSTÈMES SERVEUR
- [ ] **CollisionSystem côté serveur** (2h30)
  ```cpp
  // S'assurer que ça fonctionne sans GUI
  void CollisionSystem::update(registry& r) {
      // Détecter collisions
      // Bullets vs Enemies
      // Players vs Enemies
      // Players vs PowerUps
      
      // Envoyer notifications (via packets)
      // DESTROY_ENTITY pour les morts
  }
  ```

- [ ] **ShooterSystem côté serveur** (2h)
  - Gérer inputs de tir
  - Créer bullets
  - Validation (rate of fire)

- [ ] **SpawnSystem côté serveur** (1h30)
  - Spawn ennemis périodiquement
  - Patterns de spawn
  - Broadcast SPAWN_ENTITY

#### MERCREDI 30 (5h) - INTÉGRATION
- [ ] **Intégrer dans GameServer loop** (2h)
  - Travailler avec Dev B
  - Ordre d'exécution : Movement → Shooter → Collision → Spawn

- [ ] **Tests avec Dev B** (2h)
  - Tirs visibles
  - Collisions détectées
  - Ennemis spawned

- [ ] **Debug** (1h)
  - Fix bugs de gameplay
  - Tweaking paramètres

#### JEUDI 31 (5h) - GAMEPLAY
- [ ] **Améliorer patterns spawn** (2h)
  - Vagues d'ennemis
  - Difficulté progressive
  - Power-ups

- [ ] **Balance gameplay** (2h)
  - Vitesses
  - Dégâts
  - Rate of fire

- [ ] **Tests multi-joueurs** (1h)
  - Vérifier gameplay à 2-4 joueurs

#### VENDREDI 1 (Buffer)
- [ ] **Polish gameplay** (3-5h)
  - Fix derniers bugs
  - Améliorer feel
  - Tests finaux

---

## 📊 JALONS CRITIQUES (Checkpoints)

### ✅ LUNDI 28 SOIR (18h)
**Validation Jour 1**
- [ ] Dev A : Sequence numbers + Multi-clients + Ping/Pong ✅
- [ ] Dev B : Architecture Game Logic définie ✅
- [ ] Dev C : Metrics UI + Planning ✅
- [ ] Dev D : Systèmes analysés ✅

**Test :** Lancer 2 clients, voir ping affiché

---

### ✅ MARDI 29 SOIR (18h)
**Validation Jour 2 - CRITIQUE**
- [ ] Dev A : Packets avancés ✅
- [ ] Dev B : Game Loop serveur fonctionne ✅
- [ ] Dev C : Physics serveur OK ✅
- [ ] Dev D : Systèmes serveur implémentés ✅

**Test :** Lancer serveur, 1 client, déplacer joueur → position sync

---

### ✅ MERCREDI 30 SOIR (18h)
**Validation Jour 3 - INTÉGRATION**
- [ ] Tous : Client-Server synchronisé ✅
- [ ] 2 joueurs se voient et bougent
- [ ] Tirs fonctionnent
- [ ] Ennemis apparaissent

**Test :** Partie complète à 2 joueurs

---

### ✅ JEUDI 31 SOIR (18h)
**Validation Jour 4 - POLISH**
- [ ] Gameplay fluide
- [ ] 4 joueurs simultanés
- [ ] Metrics affichées
- [ ] Tests passés

**Test :** Démo complète 15 min

---

### ✅ VENDREDI 1 SOIR (18h)
**Validation Jour 5 - FINALISÉ**
- [ ] Tous bugs critiques fixés
- [ ] Documentation complète
- [ ] Démo répétée
- [ ] Prêt pour présentation

---

## 🚨 GESTION DES RISQUES

### Risque 1 : Game Logic serveur prend trop de temps
**Mitigation :**
- Dev C aide Dev B dès mardi après-midi
- Simplifier au maximum (pas de features fancy)
- Focus : Movement + Shoot + Basic Collision

### Risque 2 : Bugs de synchronisation
**Mitigation :**
- Logs TRÈS détaillés partout
- Tests réguliers (toutes les 2h)
- Dev A disponible pour debug réseau

### Risque 3 : Manque de temps
**Mitigation :**
- Abandonner features bonus (prediction, lag comp)
- Focus sur démo qui marche (même basique)
- Samedi = buffer complet

### Risque 4 : Intégration difficile
**Mitigation :**
- Commits réguliers
- Tests d'intégration CHAQUE SOIR
- Communication Discord constante

---

## 📞 COMMUNICATION

### Meetings Quotidiens (30 min)
- **9h** : Planning de la journée
- **13h** : Point mi-journée (quick)
- **18h** : Démo + validation checkpoint

### Discord
- Channel #networking-track2
- Partager screens/logs
- Alerter si bloqué (max 30 min seul)

### Git
```bash
# Branching strategy
main
├── dev/networking-basics (Dev A)
├── dev/game-logic-server (Dev B)
├── dev/physics-integration (Dev C)
└── dev/game-systems (Dev D)

# Merge dans main CHAQUE SOIR après validation
```

---

## 🎯 DÉMO FINALE (Dimanche)

### Scénario de Présentation (15 min)

**Partie 1 : Problèmes identifiés (2 min)**
- Montrer doc analyse
- Expliquer état initial (20%)

**Partie 2 : Solutions implémentées (8 min)**
1. **Lancer 4 clients simultanés** (2 min)
   - Montrer connexion
   - Afficher metrics (ping, FPS)

2. **Gameplay multi-joueurs** (4 min)
   - 2 joueurs se déplacent
   - Tirs synchronisés
   - Ennemis visibles par tous
   - Collisions détectées

3. **Tests réseau** (2 min)
   - Simuler lag 100ms
   - Montrer que ça reste jouable
   - Montrer detection packet loss

**Partie 3 : Architecture technique (5 min)**
- Diagramme client-server
- Expliquer packets (sequence, ping/pong)
- Montrer code key features
- Justifier choix techniques

---

## ✅ CHECKLIST FINALE (Samedi soir)

### Code
- [ ] Multi-clients fonctionnel (4+ joueurs)
- [ ] Sequence numbers implémentés
- [ ] Ping/Pong avec latency affichée
- [ ] Game Logic serveur fonctionnel
- [ ] Physics synchronisé
- [ ] Collision + Shooter + Spawn OK
- [ ] Metrics UI affichées

### Tests
- [ ] test_networking_track2.sh passe
- [ ] Tests manuels 2-4 joueurs OK
- [ ] Test avec lag simulé OK
- [ ] Aucun crash/bug critique

### Documentation
- [ ] README_NETWORKING.md à jour
- [ ] Architecture diagram (dessin/schema)
- [ ] Benchmarks performances
- [ ] Choix techniques justifiés

### Démo
- [ ] Scénario répété 3x
- [ ] Slides préparés (optionnel)
- [ ] Questions/Réponses préparées
- [ ] Vidéo backup (au cas où)

---

## 🎓 CRITÈRES DE VALIDATION (50%)

### Obligatoires
- ✅ Sequence numbers utilisés
- ✅ Multi-clients (2-4 joueurs)
- ✅ Ping/Pong fonctionnel
- ✅ Game Logic serveur
- ✅ Tests passés

### Bonus (si temps)
- ⚠️ Delta compression
- ⚠️ ACK système
- ⚠️ Client prediction basique
- ⚠️ Lobby UI

---

## 💡 CONSEILS DE SURVIE

### Pour Dev A (Networking)
- Code de NETWORKING_QUICKFIX.md est prêt → copier-coller
- Tester SOUVENT (toutes les heures)
- Logger TOUT (sequence, clients, ping)

### Pour Dev B (Game Logic)
- Faire SIMPLE au début (movement only)
- Ajouter features progressivement
- Tester CHAQUE système isolément

### Pour Dev C (Coordination)
- Checker l'avancement CONSTAMMENT
- Alerter si retard
- Aider où c'est bloqué

### Pour Dev D (Game Systems)
- Réutiliser code existant au max
- Simplifier si nécessaire
- Focus sur "ça marche" pas "c'est parfait"

### Pour TOUS
- **Dormir** : Pas de nuit blanche avant jeudi
- **Manger** : Garder l'énergie
- **Communiquer** : Dire si on est bloqué
- **Tester** : Toutes les 2h minimum
- **Committer** : Toutes les heures (petit commits)

---

## 🎯 OBJECTIF : VALIDABLE PAS PARFAIT

**On vise 50% Track = VALIDABLE**

Mieux vaut :
- ✅ Démo simple qui MARCHE
- ✅ 2 joueurs fluides
- ✅ Metrics visibles
- ✅ Tests OK

Que :
- ❌ Features complexes cassées
- ❌ 10 joueurs buggés
- ❌ Prediction qui desync
- ❌ Rien ne marche

---

**VOUS POUVEZ LE FAIRE ! 💪**

**Document créé le 28 octobre 2025 - 22h**
**Deadline : Dimanche 2 novembre - 23h59**
**Temps restant : 5 jours**

---

## 📞 CONTACT URGENCE

Si VRAIMENT bloqué :
1. Check NETWORKING_QUICKFIX.md (code prêt)
2. Check NETWORKING_ANALYSIS.md (explications)
3. Demander à l'équipe (Discord)
4. Google + Stack Overflow
5. Simplifier la feature

**GL HF ! 🚀**
