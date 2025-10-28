#!/bin/bash

# R-Type Track #2 Networking - Test automatique
# Ce script valide les fonctionnalités réseau critiques

set -e  # Exit on error

# Couleurs pour output
RED='\033[0;31m'
GREEN='\033[0;32m'
YELLOW='\033[1;33m'
BLUE='\033[0;34m'
NC='\033[0m' # No Color

echo -e "${BLUE}"
echo "╔════════════════════════════════════════════════════════════╗"
echo "║     R-Type Track #2 Networking - Tests Automatiques       ║"
echo "╔════════════════════════════════════════════════════════════╗"
echo -e "${NC}"

# Variables
BUILD_DIR="build"
SERVER_BIN="./r-type_server"
CLIENT_BIN="./r-type_client"
TEST_DURATION=15
RESULTS_FILE="networking_test_results.txt"

# Fonction pour logger
log_test() {
    local status=$1
    local message=$2
    local timestamp=$(date "+%Y-%m-%d %H:%M:%S")
    
    if [ "$status" == "OK" ]; then
        echo -e "${GREEN}✓${NC} $message"
        echo "[$timestamp] ✓ $message" >> $RESULTS_FILE
    elif [ "$status" == "FAIL" ]; then
        echo -e "${RED}✗${NC} $message"
        echo "[$timestamp] ✗ $message" >> $RESULTS_FILE
    else
        echo -e "${YELLOW}⚠${NC} $message"
        echo "[$timestamp] ⚠ $message" >> $RESULTS_FILE
    fi
}

# Fonction cleanup
cleanup() {
    echo -e "\n${YELLOW}[Cleanup]${NC} Arrêt des processus..."
    pkill -9 r-type_server 2>/dev/null || true
    pkill -9 r-type_client 2>/dev/null || true
    sleep 1
}

# Trap pour cleanup au exit
trap cleanup EXIT

# Init
echo -e "${BLUE}[Init]${NC} Initialisation des tests..."
echo "# R-Type Networking Tests - $(date)" > $RESULTS_FILE
cleanup

# Test 1: Compilation
echo -e "\n${BLUE}[Test 1/7]${NC} Vérification de la compilation..."
if [ ! -d "$BUILD_DIR" ]; then
    log_test "FAIL" "Dossier build/ non trouvé. Exécutez: mkdir build && cd build && cmake .."
    exit 1
fi

cd $BUILD_DIR

if [ ! -f "Makefile" ]; then
    log_test "WARN" "Makefile non trouvé, tentative de génération..."
    cmake .. || {
        log_test "FAIL" "Échec de cmake"
        exit 1
    }
fi

make -j4 > /dev/null 2>&1 || {
    log_test "FAIL" "Échec de compilation"
    cd ..
    exit 1
}

cd ..
log_test "OK" "Compilation réussie"

# Test 2: Binaires existants
echo -e "\n${BLUE}[Test 2/7]${NC} Vérification des binaires..."
if [ ! -f "$SERVER_BIN" ]; then
    log_test "FAIL" "Serveur non trouvé: $SERVER_BIN"
    exit 1
fi

if [ ! -f "$CLIENT_BIN" ]; then
    log_test "FAIL" "Client non trouvé: $CLIENT_BIN"
    exit 1
fi

log_test "OK" "Binaires trouvés"

# Test 3: Lancement serveur
echo -e "\n${BLUE}[Test 3/7]${NC} Lancement du serveur..."
$SERVER_BIN > server.log 2>&1 &
SERVER_PID=$!
sleep 2

if ! ps -p $SERVER_PID > /dev/null; then
    log_test "FAIL" "Serveur n'a pas démarré (voir server.log)"
    cat server.log
    exit 1
fi

log_test "OK" "Serveur démarré (PID: $SERVER_PID)"

# Test 4: Connexion client unique
echo -e "\n${BLUE}[Test 4/7]${NC} Test connexion client unique..."
$CLIENT_BIN > client1.log 2>&1 &
CLIENT1_PID=$!
sleep 3

if ! ps -p $CLIENT1_PID > /dev/null; then
    log_test "FAIL" "Client 1 n'a pas démarré (voir client1.log)"
    cat client1.log
    cleanup
    exit 1
fi

# Vérifier logs serveur pour connexion
if grep -q "New client connected\|connection accepted\|Total clients" server.log; then
    log_test "OK" "Client 1 connecté au serveur"
else
    log_test "WARN" "Pas de confirmation de connexion dans les logs serveur"
fi

# Test 5: Multi-clients (CRITIQUE)
echo -e "\n${BLUE}[Test 5/7]${NC} Test multi-clients (2-4 joueurs)..."
$CLIENT_BIN > client2.log 2>&1 &
CLIENT2_PID=$!
sleep 2

if ! ps -p $CLIENT2_PID > /dev/null; then
    log_test "FAIL" "Client 2 n'a pas démarré"
    cleanup
    exit 1
fi

# Lancer clients 3 et 4
$CLIENT_BIN > client3.log 2>&1 &
CLIENT3_PID=$!
sleep 1

$CLIENT_BIN > client4.log 2>&1 &
CLIENT4_PID=$!
sleep 2

# Compter les clients connectés
CLIENT_COUNT=$(ps aux | grep -c "[r]-type_client" || echo 0)

if [ "$CLIENT_COUNT" -ge 2 ]; then
    log_test "OK" "Multi-clients supporté ($CLIENT_COUNT clients actifs)"
else
    log_test "FAIL" "Multi-clients non fonctionnel (seulement $CLIENT_COUNT client)"
fi

# Vérifier logs serveur
if grep -q "Total clients: [2-9]\|clients: [2-9]" server.log; then
    log_test "OK" "Serveur reconnaît plusieurs clients"
else
    log_test "WARN" "Serveur ne semble pas tracker plusieurs clients"
fi

# Test 6: Sequence numbers
echo -e "\n${BLUE}[Test 6/7]${NC} Vérification sequence numbers..."
sleep 3

# Vérifier dans les logs client
HAS_SEQUENCE=false
for log_file in client*.log; do
    if grep -q "seq=\|sequence=\|Sending input seq" "$log_file"; then
        HAS_SEQUENCE=true
        break
    fi
done

if [ "$HAS_SEQUENCE" = true ]; then
    log_test "OK" "Sequence numbers utilisés dans les packets"
else
    log_test "FAIL" "Sequence numbers NON IMPLÉMENTÉS (voir TODO ligne 280-281)"
fi

# Vérifier détection de pertes côté serveur
if grep -q "Lost.*packet\|packet loss\|duplicate packet" server.log; then
    log_test "OK" "Serveur détecte les pertes/duplications"
else
    log_test "WARN" "Pas de détection de pertes visible dans les logs"
fi

# Test 7: Ping/Pong
echo -e "\n${BLUE}[Test 7/7]${NC} Vérification Ping/Pong..."
sleep 3

HAS_PING=false
for log_file in client*.log; do
    if grep -q "RTT:\|Ping:\|PONG\|latency" "$log_file"; then
        HAS_PING=true
        # Extraire une valeur de ping si disponible
        PING_VALUE=$(grep -o "RTT: [0-9.]*ms\|Ping: [0-9.]*ms" "$log_file" | head -n 1 || echo "non mesuré")
        break
    fi
done

if [ "$HAS_PING" = true ]; then
    log_test "OK" "Système Ping/Pong fonctionnel ($PING_VALUE)"
else
    log_test "FAIL" "Ping/Pong NON IMPLÉMENTÉ"
fi

# Test bonus: Vérifier si des metrics sont affichés
echo -e "\n${BLUE}[Bonus]${NC} Vérification network metrics..."
if grep -q "FPS:\|Bandwidth:\|Entities:" client1.log; then
    log_test "OK" "Network metrics affichés"
else
    log_test "WARN" "Pas de network metrics visuels (recommandé pour démo)"
fi

# Résumé des tests
echo -e "\n${BLUE}"
echo "╔════════════════════════════════════════════════════════════╗"
echo "║                      RÉSUMÉ DES TESTS                      ║"
echo "╔════════════════════════════════════════════════════════════╗"
echo -e "${NC}"

# Compter les résultats
TOTAL_TESTS=7
PASSED=$(grep -c "✓" $RESULTS_FILE || echo 0)
FAILED=$(grep -c "✗" $RESULTS_FILE || echo 0)
WARNINGS=$(grep -c "⚠" $RESULTS_FILE || echo 0)

echo -e "Tests réussis  : ${GREEN}$PASSED${NC} / $TOTAL_TESTS"
echo -e "Tests échoués  : ${RED}$FAILED${NC} / $TOTAL_TESTS"
echo -e "Avertissements : ${YELLOW}$WARNINGS${NC}"

# Calcul du score
SCORE=$((PASSED * 100 / TOTAL_TESTS))

echo -e "\nScore Track #2 : ${BLUE}$SCORE%${NC}"

# Recommandations basées sur les résultats
echo -e "\n${BLUE}[Recommandations]${NC}"

if [ $FAILED -gt 0 ]; then
    echo -e "${RED}⚠ Actions critiques requises :${NC}"
    
    if ! grep -q "✓.*Sequence numbers" $RESULTS_FILE; then
        echo "  → Implémenter sequence numbers (30 min) - CRITIQUE"
    fi
    
    if ! grep -q "✓.*Multi-clients" $RESULTS_FILE; then
        echo "  → Corriger multi-clients (1h) - CRITIQUE"
    fi
    
    if ! grep -q "✓.*Ping/Pong" $RESULTS_FILE; then
        echo "  → Ajouter Ping/Pong (45 min) - CRITIQUE"
    fi
    
    echo ""
    echo -e "${YELLOW}→ Consulter NETWORKING_QUICKFIX.md pour le code prêt à l'emploi${NC}"
fi

if [ $SCORE -ge 70 ]; then
    echo -e "${GREEN}✓ Bon niveau ! Track validable${NC}"
elif [ $SCORE -ge 50 ]; then
    echo -e "${YELLOW}⚠ Niveau acceptable, mais améliorations nécessaires${NC}"
else
    echo -e "${RED}✗ Niveau insuffisant. Quick Wins recommandés (3h)${NC}"
fi

# Afficher les logs
echo -e "\n${BLUE}[Logs]${NC}"
echo "Logs serveur : server.log"
echo "Logs clients : client1.log, client2.log, client3.log, client4.log"
echo "Résultats    : $RESULTS_FILE"

# Attendre avant cleanup
echo -e "\n${YELLOW}[Info]${NC} Processus en cours d'exécution pour inspection..."
echo "Appuyez sur Ctrl+C pour arrêter (cleanup automatique)"
sleep 5

# Le trap cleanup s'exécutera automatiquement
echo -e "\n${GREEN}[Tests terminés]${NC}"
echo -e "Rapport complet : ${BLUE}$RESULTS_FILE${NC}"

exit 0
