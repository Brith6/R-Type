# ⚡ PLAN 5 JOURS - Vue Rapide

## 🎯 Objectif : 50% Track (Validable) d'ici Dimanche

---

## 👥 Équipe (4 devs)

| Dev | Rôle | Focus |
|-----|------|-------|
| **Dev A** | Packets/Build | Networking (sequence, multi-clients, ping) |
| **Dev B** | GUI/Logic | Game Logic serveur (À REFAIRE) |
| **Dev C (TOI)** | Physics | Physics serveur + Coordination |
| **Dev D** | Collision/Spawn | Game Systems serveur |

---

## 📅 Planning Jour par Jour

### 🔥 LUNDI 28 (Aujourd'hui) - FONDATIONS
**Dev A** : Sequence numbers + Multi-clients + Ping/Pong (5h)
**Dev B** : Analyser + Planifier Game Logic serveur (5h)
**Dev C** : Coordination + Metrics UI (5h)
**Dev D** : Analyser systèmes existants (5h)

**✅ Checkpoint 18h** : 2 clients connectés, ping affiché

---

### ⚡ MARDI 29 - GAME LOGIC SERVEUR
**Dev A** : Packets avancés (5h)
**Dev B** : Game Loop + Movement serveur (6h) ← CRITIQUE
**Dev C** : Physics serveur (5h)
**Dev D** : Collision + Shooter + Spawn serveur (6h)

**✅ Checkpoint 18h** : 1 joueur bouge sur serveur

---

### 🔗 MERCREDI 30 - INTÉGRATION
**Tous** : Sync Client-Server (5h chacun)
- 2 joueurs se voient
- Tirs fonctionnent
- Ennemis apparaissent

**✅ Checkpoint 18h** : Partie à 2 joueurs

---

### 🎨 JEUDI 31 - POLISH
**Tous** : Tests + Debug + Metrics (5h chacun)

**✅ Checkpoint 18h** : Démo 15 min prête

---

### 🔧 VENDREDI 1 - BUFFER
**Tous** : Fix bugs + Doc + Répétition (3-5h)

**✅ Checkpoint 18h** : 100% prêt

---

### ✅ SAMEDI 2 - VALIDATION
**Matin** : Derniers tests
**Après-midi** : Répétition démo x3

---

### 🎓 DIMANCHE 3 - PRÉSENTATION

---

## 🚨 PRIORITÉS ABSOLUES

### Must Have (Non-négociable)
1. ✅ Multi-clients (2-4 joueurs)
2. ✅ Sequence numbers
3. ✅ Ping/Pong
4. ✅ Game Logic serveur fonctionnel
5. ✅ Movement synchronisé

### Nice to Have (Si temps)
6. ⚠️ Collision serveur
7. ⚠️ Tirs synchronisés
8. ⚠️ Ennemis spawn
9. ⚠️ Metrics UI

### Abandon (Pas le temps)
❌ Client-side prediction
❌ Lag compensation
❌ Delta compression
❌ Lobby fancy

---

## ⚡ Code Prêt à Utiliser

Tout le code est dans :
```bash
cat NETWORKING_QUICKFIX.md
```

**Dev A** : Sections 1, 2, 3 (copier-coller direct)
**Dev B** : Créer GameServer.cpp (exemple fourni)
**Dev C** : Section 4 (Metrics UI)
**Dev D** : Adapter systèmes existants

---

## 📞 Communication

### Discord : #rtype-urgence
- Point 9h, 13h, 18h (30 min)
- Alerter si bloqué >30 min

### Git
```bash
# Commits TOUTES LES HEURES
git add .
git commit -m "feat: description courte"
git push

# Merge main CHAQUE SOIR après checkpoint
```

---

## ✅ Tests Quotidiens

```bash
# À 18h CHAQUE JOUR
./test_networking_track2.sh

# Tests manuels
./r-type_server &
./r-type_client &
./r-type_client  # 2ème client
```

---

## 🎯 Démo Finale (15 min)

1. **Montrer problèmes** (2 min)
2. **Lancer 4 clients** (8 min)
   - Metrics affichées
   - Multi-joueurs qui marche
   - Test avec lag
3. **Expliquer technique** (5 min)

---

## 💡 Règle d'Or

**SIMPLE > PARFAIT**

Mieux vaut :
- ✅ 2 joueurs fluides
- ✅ Movement sync
- ✅ Metrics visibles

Que :
- ❌ 10 features cassées
- ❌ Code complexe bugué
- ❌ Rien qui marche

---

## 🚨 Si Bloqué

1. Check NETWORKING_QUICKFIX.md
2. Demander sur Discord
3. Simplifier la feature
4. Demander aide équipe

**Max 30 min seul sur un bug !**

---

## 📊 Score Cible

```
Lundi    : 20% → 30%  (Networking basics)
Mardi    : 30% → 40%  (Game Logic)
Mercredi : 40% → 45%  (Intégration)
Jeudi    : 45% → 50%  (Polish)
Vendredi : 50%+       (Bonus)
```

**50% = VALIDÉ ✅**

---

**GL TEAM ! ON PEUT LE FAIRE ! 💪🚀**

**Fichier détaillé : TEAM_PLAN_5DAYS.md**
