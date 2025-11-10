#!/bin/bash

# Script pour lancer facilement un jeu R-Type en réseau

echo "=== R-Type - Lanceur de jeu en réseau ==="
echo ""

# Vérifier si le serveur tourne
if ! pgrep -x "r-type_server" > /dev/null; then
    echo "❌ Le serveur n'est pas lancé!"
    echo "Lancez d'abord le serveur avec: ./r-type_server"
    exit 1
fi

echo "✓ Serveur détecté"
echo ""

# Paramètres par défaut
DEFAULT_HOST="127.0.0.1"
DEFAULT_PORT="4242"

# Utiliser les arguments ou valeurs par défaut
HOST="${1:-$DEFAULT_HOST}"
PORT="${2:-$DEFAULT_PORT}"

echo "Configuration:"
echo "  Serveur: $HOST:$PORT"
echo ""
echo "Lancement du client..."
echo "━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━"
echo ""

# Lancer le client
./r-type_client "$HOST" "$PORT"

echo ""
echo "Client terminé."
