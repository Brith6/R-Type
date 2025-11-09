# 🚀 Guide Rapide Évaluateur - R-Type Lobby System

## ⚡ Test rapide (5 minutes)

### 1. Compilation (30 secondes)

```bash
make r-type_server
./compile_lobby_client.sh
./compile_metrics_demo.sh  # 🎉 NOUVEAU!
```

### 2. Lancer le serveur (Terminal 1)

```bash
./r-type_server
# Note le port affiché : [SERVER HUB]: Creation (Port = 44171)
```

### 3. Lancer le client

**Option A : Test fonctionnel rapide**
```bash
# Terminal 2
./lobby_client_test 44171
```

**Option B : Dashboard métriques temps réel** 🎉 **NOUVEAU!**
```bash
# Terminal 2
./metrics_demo 44171
# Affiche un dashboard coloré en temps réel
# Laisse tourner 15 secondes pour voir les métriques
```

### 4. Résultat attendu

**Client (lobby_client_test) :**
```
✅ Room list received: 1 rooms
✅ Room created! ID: 1000 Port: 5242
✅ Room joined! ID: 1000 Port: 53085

=== NETWORK METRICS ===
Average RTT: 1.06 ms              ✅ Latence
Packets sent: 4                   ✅ Tous envoyés
Bandwidth (up): 0.03 KB/s         ✅ Trafic
```

**Client (metrics_demo) :** 🎉
```
╔════════════════════════════════════════════════════════════╗
║           NETWORK METRICS DASHBOARD - R-TYPE              ║
╚════════════════════════════════════════════════════════════╝

📡 LATENCY (RTT)
├─ Current RTT:    0.87 ms
├─ Average RTT:    1.06 ms
└─ Connection:    EXCELLENT ★★★★★  ✅

📊 BANDWIDTH
├─ Upload:         0.03 KB/s      ✅
└─ Download:       0.01 KB/s      ✅

📦 PACKETS
├─ Sent:           4              ✅
├─ Received:       4              ✅
```

**Serveur :**
```
[ServerHub] Client requests room list
[ServerHub] Creating room: TestRoom
[ServerHub] Client joins room: 1000
```

---

## 📋 Checklist Track #2 - Networking

### Architecture (3 pts)
- ✅ **ClientHub** : TCP client avec callbacks
- ✅ **ServerHub** : TCP server multi-clients
- ✅ **Communication bidirectionnelle** : Lobby persistant

**Code :** `Networking/client/ClientHub.cpp`, `Networking/server/ServerHub.cpp`

### Système Lobby (4 pts)
- ✅ **LOGIN** : Authentification username/password/game
- ✅ **LIST_ROOMS** : Liste rooms avec port/joueurs/status
- ✅ **CREATE_ROOM** : Création room nommée avec port UDP
- ✅ **JOIN_ROOM** : Jointure room existante

**Code :** `RType-Game/Packets/LobbyPacket.cpp`, `ServerHub::handleLobbyPacket()`

### PacketsManager (2 pts)
- ✅ **Sérialisation** : Automatic avec Factory pattern
- ✅ **Compression** : LZ4
- ✅ **Encryption** : XOR (seed 0xAA)

**Code :** `Networking/PacketsManager.cpp`, `Networking/compress.cpp`

### Données correctes (1 pt)
- ✅ **Ports UDP réels** : RoomSlots tracking
- ✅ **Nombre joueurs** : assigned counter
- ✅ **Gestion erreurs** : "Room not found"

**Vérification :** Regarder les logs client/serveur, les ports doivent correspondre

### Network Metrics UI (1.5 pts) 🎉 **BONUS!**
- ✅ **RTT tracking** : Latence moyenne et instantanée
- ✅ **Bandwidth display** : Upload/Download en KB/s
- ✅ **Packet statistics** : Compteurs + taille moyenne
- ✅ **Dashboard temps réel** : Affichage coloré avec qualité (★★★★★)

**Code :** `Networking/client/main_metrics_demo.cpp`, `ClientHub.cpp` (RTT tracking)  
**Test :** `./metrics_demo 44171` → Dashboard interactif

---

## 🔍 Points à vérifier

### 1. Communication TCP
```bash
# Vérifier que le client se connecte
grep "Connected to" <output_client>
# → Doit afficher "Connected to 127.0.0.1:<port>"
```

### 2. Packets envoyés
```bash
# Côté client
grep "Sent packet type" <output_client>
# → Doit montrer types 1 (LOGIN) et 48 (LOBBY)
```

### 3. Callbacks appelés
```bash
# Côté client
grep "✅" <output_client>
# → Doit montrer 3-4 callbacks réussis
```

### 4. Serveur traite les packets
```bash
# Côté serveur
grep "ServerHub" <output_server>
# → Doit montrer "Client requests room list", "Creating room", "Client joins"
```

### 5. Network Metrics 🎉 **NOUVEAU!**
```bash
# Vérifier affichage RTT
./metrics_demo 44171 | grep "RTT"
# → Doit montrer "Current RTT: X.XX ms" et "Average RTT: X.XX ms"

# Vérifier dashboard complet
./metrics_demo 44171
# → Doit afficher tableau avec 📡📊📦💾⏱️ et ★★★★★
```

---

## 📂 Structure code

```
Networking/
├── client/
│   ├── ClientHub.cpp              ← TCP Lobby client ⭐
│   ├── ClientRoom.cpp             ← UDP Game client
│   ├── main_lobby_test.cpp        ← Test fonctionnel ⭐
│   └── main_metrics_demo.cpp      ← Dashboard métriques ⭐ 🎉
├── server/
│   ├── ServerHub.cpp              ← TCP Lobby server ⭐
│   ├── ServerRoom.cpp             ← UDP Game server
│   └── RoomManager.cpp            ← Gestion rooms
├── PacketsManager.cpp             ← Sérialisation/compression ⭐
└── LoginPackets.hpp               ← LOGIN/RESPONSE packets

RType-Game/Packets/
└── LobbyPacket.cpp                ← LOBBY actions ⭐
```

---

## 🎯 Points Track #2 obtenus

| Critère | Points | Status |
|---------|--------|--------|
| Architecture Client/Server TCP | 2 | ✅ |
| Système Lobby complet | 3 | ✅ |
| Liste/Création/Jointure rooms | 3 | ✅ |
| PacketsManager (sérialization) | 1 | ✅ |
| Données correctes (ports/joueurs) | 1 | ✅ |
| **Network Metrics UI** 🎉 | **1.5** | **✅** |
| **TOTAL** | **11.5** | **✅** |

---

## 📖 Documentation complète

→ Voir `README_LOBBY_SYSTEM.md` pour :
- Architecture détaillée
- Diagrammes TCP/UDP
- API complète

→ Voir `README_NETWORK_METRICS.md` pour : 🎉
- Système de métriques
- Dashboard temps réel
- Calculs RTT/Bandwidth
- Architecture détaillée
- Protocole réseau
- API complète
- Exemples d'utilisation

---

## ❓ FAQ Évaluation

**Q: Le port affiché est négatif (-20815), c'est normal ?**  
R: Oui, c'est un problème d'affichage signed/unsigned. Le port réel est correct (vérifier côté serveur).

**Q: Comment vérifier que les ports UDP sont corrects ?**  
R: Comparer les logs client et serveur. Ex: Client dit "Port: 36313", serveur dit "Creation (port = 36313)".

**Q: Pourquoi 2 rooms sont créées au login ?**  
R: Le serveur crée automatiquement une room au LOGIN pour permettre le jeu immédiat. C'est intentionnel.

**Q: Le test se termine, c'est normal ?**  
R: Oui, `main_lobby_test.cpp` est un test automatique qui se déconnecte après avoir testé toutes les fonctionnalités.

**Q: Comment tester avec plusieurs clients ?**  
R: Lancer `./lobby_client_test <port>` dans plusieurs terminaux simultanément.

---

## 🚀 Pour aller plus loin

Si temps supplémentaire :
1. Lire les logs détaillés des deux côtés
2. Tester avec 2-3 clients simultanés
3. Regarder `ServerHub::handleLobbyPacket()` pour voir le dispatch
4. Examiner `LobbyPacket::serialize()` pour comprendre le protocole

---

**Temps total test** : ~5 minutes  
**Fichiers clés** : 5 fichiers (ClientHub, ServerHub, PacketsManager, LobbyPacket, main_lobby_test)  
**Lignes de code** : ~2000 lignes pour le système complet
