#!/bin/bash

# ============================================
# Script d'initialisation Git pour CI/CD
# ============================================

set -e

# Couleurs
RED='\033[0;31m'
GREEN='\033[0;32m'
YELLOW='\033[1;33m'
BLUE='\033[0;34m'
NC='\033[0m'

echo -e "${BLUE}========================================${NC}"
echo -e "${BLUE}🚀 Initialisation Git pour CI/CD${NC}"
echo -e "${BLUE}========================================${NC}"
echo ""

# Vérifier que nous sommes dans un repo Git
if ! git rev-parse --git-dir > /dev/null 2>&1; then
    echo -e "${RED}❌ Erreur: Ce n'est pas un repository Git${NC}"
    echo -e "${YELLOW}💡 Exécutez d'abord: git init${NC}"
    exit 1
fi

# Afficher les fichiers CI/CD à ajouter
echo -e "${YELLOW}📋 Fichiers CI/CD à ajouter:${NC}"
echo ""

FILES_TO_ADD=(
    ".github/workflows/build.yaml"
    "docker/Dockerfile.server"
    "docker/Dockerfile.client"
    "docker/docker-compose.yml"
    "docker/README.md"
    ".dockerignore"
    "test_ci_pipeline.sh"
    "validate_ci_setup.sh"
    "CI_CD_README.md"
    "GITHUB_SETUP.md"
    "QUICKSTART_CI_CD.md"
)

for file in "${FILES_TO_ADD[@]}"; do
    if [ -e "$file" ]; then
        echo -e "   ${GREEN}✓${NC} $file"
    else
        echo -e "   ${RED}✗${NC} $file ${YELLOW}(manquant)${NC}"
    fi
done

echo ""

# Demander confirmation
echo -e "${YELLOW}❓ Voulez-vous ajouter ces fichiers au repository ?${NC}"
read -p "   [o/N]: " -n 1 -r
echo

if [[ ! $REPLY =~ ^[Oo]$ ]]; then
    echo -e "${YELLOW}⏭️  Opération annulée${NC}"
    exit 0
fi

# Ajouter les fichiers
echo -e "${BLUE}📦 Ajout des fichiers...${NC}"
git add .github/workflows/ docker/ .dockerignore *.sh CI_CD_README.md GITHUB_SETUP.md QUICKSTART_CI_CD.md

echo -e "${GREEN}✅ Fichiers ajoutés${NC}"
echo ""

# Afficher le statut
echo -e "${YELLOW}📊 Status Git:${NC}"
git status --short | grep "^A" || echo "Aucun fichier staged"
echo ""

# Proposer de commit
echo -e "${YELLOW}❓ Voulez-vous créer le commit ?${NC}"
read -p "   [o/N]: " -n 1 -r
echo

if [[ ! $REPLY =~ ^[Oo]$ ]]; then
    echo -e "${YELLOW}💡 Fichiers ajoutés mais pas committé.${NC}"
    echo -e "${YELLOW}   Pour commit: ${GREEN}git commit -m 'ci: setup CI/CD pipeline'${NC}"
    exit 0
fi

# Créer le commit
COMMIT_MSG="ci: setup CI/CD pipeline with Docker deployment

✨ Features:
- GitHub Actions workflow for CI/CD
- Automatic build on push to main/dev/develop
- Docker images for server and client
- Automatic deployment to GHCR
- Build artifacts retention (7 days)
- Docker Compose orchestration

📦 Files added:
- .github/workflows/build.yaml
- docker/Dockerfile.{server,client}
- docker/docker-compose.yml
- Test and validation scripts

📖 Documentation:
- CI_CD_README.md (complete guide)
- GITHUB_SETUP.md (GitHub configuration)
- QUICKSTART_CI_CD.md (quick start)
- docker/README.md (Docker usage)"

git commit -m "$COMMIT_MSG"

echo -e "${GREEN}✅ Commit créé${NC}"
echo ""

# Afficher le dernier commit
echo -e "${YELLOW}📝 Dernier commit:${NC}"
git log -1 --oneline
echo ""

# Proposer de push
echo -e "${YELLOW}❓ Voulez-vous push sur le remote ?${NC}"
echo -e "${RED}   ⚠️  Cela déclenchera le pipeline CI/CD !${NC}"
read -p "   [o/N]: " -n 1 -r
echo

if [[ ! $REPLY =~ ^[Oo]$ ]]; then
    echo -e "${YELLOW}💡 Commit créé mais pas pushé.${NC}"
    echo -e "${YELLOW}   Pour push: ${GREEN}git push origin $(git branch --show-current)${NC}"
    echo ""
    echo -e "${YELLOW}📋 Avant de pusher, assurez-vous de:${NC}"
    echo -e "   1. Avoir configuré GitHub Actions (voir GITHUB_SETUP.md)"
    echo -e "   2. Avoir testé localement: ${GREEN}./test_ci_pipeline.sh${NC}"
    echo -e "   3. Avoir validé la config: ${GREEN}./validate_ci_setup.sh${NC}"
    exit 0
fi

# Push vers le remote
CURRENT_BRANCH=$(git branch --show-current)
echo -e "${BLUE}⬆️  Push vers origin/$CURRENT_BRANCH...${NC}"

if git push origin "$CURRENT_BRANCH"; then
    echo -e "${GREEN}✅ Push réussi !${NC}"
    echo ""
    echo -e "${BLUE}========================================${NC}"
    echo -e "${GREEN}🎉 Pipeline CI/CD déclenché !${NC}"
    echo -e "${BLUE}========================================${NC}"
    echo ""
    echo -e "${YELLOW}📊 Suivre l'exécution:${NC}"
    echo ""
    
    # Obtenir l'URL du repository
    REPO_URL=$(git config --get remote.origin.url | sed 's/\.git$//' | sed 's/git@github.com:/https:\/\/github.com\//')
    
    echo -e "   ${GREEN}Interface web:${NC}"
    echo -e "   $REPO_URL/actions"
    echo ""
    
    if command -v gh &> /dev/null; then
        echo -e "   ${GREEN}Via GitHub CLI:${NC}"
        echo -e "   ${BLUE}gh run watch${NC}"
        echo ""
        echo -e "${YELLOW}❓ Lancer gh run watch maintenant ?${NC}"
        read -p "   [o/N]: " -n 1 -r
        echo
        if [[ $REPLY =~ ^[Oo]$ ]]; then
            gh run watch
        fi
    else
        echo -e "   ${YELLOW}💡 Installez GitHub CLI pour suivre en temps réel:${NC}"
        echo -e "   https://cli.github.com/"
    fi
    echo ""
    echo -e "${GREEN}✨ Le build devrait prendre 5-10 minutes${NC}"
    echo -e "${GREEN}🐳 Les images Docker seront publiées sur GHCR si le build réussit${NC}"
    echo ""
else
    echo -e "${RED}❌ Erreur lors du push${NC}"
    echo -e "${YELLOW}💡 Vérifiez votre connexion et vos permissions${NC}"
    exit 1
fi

echo -e "${BLUE}========================================${NC}"
echo -e "${GREEN}✅ Configuration CI/CD terminée !${NC}"
echo -e "${BLUE}========================================${NC}"
