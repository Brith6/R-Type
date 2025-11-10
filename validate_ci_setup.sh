#!/bin/bash

# ============================================
# Script de validation de la configuration CI/CD
# ============================================

set -e

# Couleurs
RED='\033[0;31m'
GREEN='\033[0;32m'
YELLOW='\033[1;33m'
BLUE='\033[0;34m'
NC='\033[0m'

echo -e "${BLUE}========================================${NC}"
echo -e "${BLUE}🔍 Validation Configuration CI/CD${NC}"
echo -e "${BLUE}========================================${NC}"
echo ""

ERRORS=0
WARNINGS=0

# ============================================
# Vérifier les fichiers nécessaires
# ============================================
echo -e "${YELLOW}📂 Vérification des fichiers...${NC}"

FILES=(
    ".github/workflows/build.yaml:Workflow GitHub Actions"
    "docker/Dockerfile.server:Dockerfile serveur"
    "docker/Dockerfile.client:Dockerfile client"
    "docker/docker-compose.yml:Docker Compose"
    ".dockerignore:Docker ignore file"
    "CMakeLists.txt:CMake configuration"
    "conanfile.txt:Conan dependencies"
)

for item in "${FILES[@]}"; do
    IFS=':' read -r file desc <<< "$item"
    if [ -f "$file" ]; then
        echo -e "${GREEN}✅ $desc${NC} ($file)"
    else
        echo -e "${RED}❌ $desc manquant${NC} ($file)"
        ((ERRORS++))
    fi
done

echo ""

# ============================================
# Vérifier la syntaxe du workflow
# ============================================
echo -e "${YELLOW}🔍 Vérification du workflow YAML...${NC}"

if command -v yamllint &> /dev/null; then
    if yamllint .github/workflows/build.yaml 2>/dev/null; then
        echo -e "${GREEN}✅ Syntaxe YAML valide${NC}"
    else
        echo -e "${RED}❌ Erreurs de syntaxe YAML${NC}"
        ((ERRORS++))
    fi
else
    echo -e "${YELLOW}⚠️  yamllint non installé, syntaxe non vérifiée${NC}"
    ((WARNINGS++))
fi

echo ""

# ============================================
# Vérifier les branches Git
# ============================================
echo -e "${YELLOW}🌳 Vérification Git...${NC}"

if git rev-parse --git-dir > /dev/null 2>&1; then
    echo -e "${GREEN}✅ Repository Git initialisé${NC}"
    
    CURRENT_BRANCH=$(git branch --show-current)
    echo -e "   Branche actuelle: ${BLUE}$CURRENT_BRANCH${NC}"
    
    # Vérifier les branches configurées dans le workflow
    MONITORED_BRANCHES=("main" "dev" "develop")
    for branch in "${MONITORED_BRANCHES[@]}"; do
        if git show-ref --verify --quiet refs/heads/$branch; then
            echo -e "${GREEN}   ✅ Branche '$branch' existe${NC}"
        else
            echo -e "${YELLOW}   ⚠️  Branche '$branch' n'existe pas encore${NC}"
            ((WARNINGS++))
        fi
    done
else
    echo -e "${RED}❌ Pas un repository Git${NC}"
    ((ERRORS++))
fi

echo ""

# ============================================
# Vérifier Docker
# ============================================
echo -e "${YELLOW}🐳 Vérification Docker...${NC}"

if command -v docker &> /dev/null; then
    echo -e "${GREEN}✅ Docker installé${NC}"
    DOCKER_VERSION=$(docker --version | grep -oP '\d+\.\d+\.\d+')
    echo -e "   Version: $DOCKER_VERSION"
    
    if docker info &> /dev/null; then
        echo -e "${GREEN}✅ Docker daemon en cours d'exécution${NC}"
    else
        echo -e "${YELLOW}⚠️  Docker daemon n'est pas démarré${NC}"
        ((WARNINGS++))
    fi
else
    echo -e "${RED}❌ Docker non installé${NC}"
    ((ERRORS++))
fi

echo ""

# ============================================
# Vérifier les dépendances de build
# ============================================
echo -e "${YELLOW}🔧 Vérification des dépendances...${NC}"

DEPS=("cmake" "g++" "python3" "conan")
for dep in "${DEPS[@]}"; do
    if command -v $dep &> /dev/null; then
        VERSION=$($dep --version 2>/dev/null | head -1 | grep -oP '\d+\.\d+(\.\d+)?' || echo "?")
        echo -e "${GREEN}✅ $dep${NC} (version: $VERSION)"
    else
        echo -e "${YELLOW}⚠️  $dep non installé${NC}"
        ((WARNINGS++))
    fi
done

echo ""

# ============================================
# Vérifier la structure du projet
# ============================================
echo -e "${YELLOW}📁 Vérification structure projet...${NC}"

DIRS=(
    "GameEngine"
    "RType-Game"
    "Networking"
    "Client"
    "LibEngine"
    "Assets"
)

for dir in "${DIRS[@]}"; do
    if [ -d "$dir" ]; then
        echo -e "${GREEN}✅ $dir/${NC}"
    else
        echo -e "${YELLOW}⚠️  $dir/ manquant${NC}"
        ((WARNINGS++))
    fi
done

echo ""

# ============================================
# Vérifier les binaires existants
# ============================================
echo -e "${YELLOW}🎯 Vérification binaires...${NC}"

BINARIES=("r-type_server" "r-type_client" "rtype_game")
BINARIES_FOUND=0

for binary in "${BINARIES[@]}"; do
    if [ -f "$binary" ]; then
        SIZE=$(du -h "$binary" | cut -f1)
        echo -e "${GREEN}✅ $binary${NC} ($SIZE)"
        ((BINARIES_FOUND++))
    else
        echo -e "${YELLOW}⚠️  $binary non compilé${NC}"
    fi
done

if [ $BINARIES_FOUND -eq 0 ]; then
    echo -e "${YELLOW}💡 Aucun binaire trouvé. Exécutez './test_ci_pipeline.sh' pour compiler.${NC}"
fi

echo ""

# ============================================
# Vérifier GitHub CLI (optionnel)
# ============================================
echo -e "${YELLOW}🔐 Vérification GitHub CLI...${NC}"

if command -v gh &> /dev/null; then
    echo -e "${GREEN}✅ GitHub CLI installé${NC}"
    
    if gh auth status &> /dev/null; then
        echo -e "${GREEN}✅ Authentifié sur GitHub${NC}"
        
        # Vérifier si on est dans un repo GitHub
        if gh repo view &> /dev/null; then
            REPO=$(gh repo view --json nameWithOwner -q .nameWithOwner)
            echo -e "   Repository: ${BLUE}$REPO${NC}"
            
            # Vérifier GitHub Actions
            if gh workflow list &> /dev/null; then
                WORKFLOW_COUNT=$(gh workflow list | wc -l)
                echo -e "${GREEN}✅ $WORKFLOW_COUNT workflow(s) détecté(s)${NC}"
            fi
        fi
    else
        echo -e "${YELLOW}⚠️  Non authentifié sur GitHub${NC}"
        echo -e "   Exécutez: ${BLUE}gh auth login${NC}"
        ((WARNINGS++))
    fi
else
    echo -e "${YELLOW}⚠️  GitHub CLI non installé${NC}"
    echo -e "   Installation: ${BLUE}https://cli.github.com/${NC}"
    ((WARNINGS++))
fi

echo ""

# ============================================
# Recommandations
# ============================================
echo -e "${YELLOW}💡 Recommandations...${NC}"

echo ""
echo "📋 Checklist avant le premier push:"
echo ""
echo "  1. ${BLUE}Configuration GitHub${NC}"
echo "     - Activer GitHub Actions dans Settings"
echo "     - Configurer les permissions (read/write)"
echo "     - Optionnel: protéger la branche main"
echo ""
echo "  2. ${BLUE}Tests locaux${NC}"
echo "     - Exécuter: ${GREEN}./test_ci_pipeline.sh${NC}"
echo "     - Vérifier la compilation"
echo "     - Tester les binaires"
echo ""
echo "  3. ${BLUE}Premier déploiement${NC}"
echo "     - Commit: ${GREEN}git add . && git commit -m 'ci: setup CI/CD'${NC}"
echo "     - Push: ${GREEN}git push origin main${NC}"
echo "     - Suivre: ${GREEN}gh run watch${NC}"
echo ""
echo "  4. ${BLUE}Configuration Docker Registry${NC}"
echo "     - Les images seront sur: ghcr.io/OWNER/REPO"
echo "     - Pour pull: créer un GitHub PAT avec 'read:packages'"
echo ""

# ============================================
# Résumé
# ============================================
echo -e "${BLUE}========================================${NC}"
if [ $ERRORS -eq 0 ]; then
    echo -e "${GREEN}✅ Validation réussie !${NC}"
    if [ $WARNINGS -gt 0 ]; then
        echo -e "${YELLOW}⚠️  $WARNINGS avertissement(s)${NC}"
    fi
else
    echo -e "${RED}❌ $ERRORS erreur(s) détectée(s)${NC}"
    echo -e "${YELLOW}⚠️  $WARNINGS avertissement(s)${NC}"
fi
echo -e "${BLUE}========================================${NC}"
echo ""

# ============================================
# Prochaines étapes
# ============================================
if [ $ERRORS -eq 0 ]; then
    echo -e "${GREEN}🚀 Prêt pour le CI/CD !${NC}"
    echo ""
    echo "Prochaines étapes:"
    echo "  1. Tester localement: ${BLUE}./test_ci_pipeline.sh${NC}"
    echo "  2. Lire la doc: ${BLUE}cat CI_CD_README.md${NC}"
    echo "  3. Configurer GitHub: ${BLUE}cat GITHUB_SETUP.md${NC}"
    echo "  4. Push: ${BLUE}git push origin main${NC}"
    echo ""
    exit 0
else
    echo -e "${RED}⚠️  Corrigez les erreurs avant de continuer${NC}"
    echo ""
    exit 1
fi
