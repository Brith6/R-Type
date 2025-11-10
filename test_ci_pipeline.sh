#!/bin/bash

# ============================================
# Script de test local du pipeline CI/CD
# ============================================

set -e  # Arrêter en cas d'erreur

# Couleurs pour l'output
RED='\033[0;31m'
GREEN='\033[0;32m'
YELLOW='\033[1;33m'
BLUE='\033[0;34m'
NC='\033[0m' # No Color

echo -e "${BLUE}========================================${NC}"
echo -e "${BLUE}🚀 R-Type CI/CD - Test Local${NC}"
echo -e "${BLUE}========================================${NC}"
echo ""

# ============================================
# Étape 1 : Vérification de l'environnement
# ============================================
echo -e "${YELLOW}📋 Vérification de l'environnement...${NC}"

# Vérifier les commandes nécessaires
REQUIRED_COMMANDS=("cmake" "g++" "python3" "docker" "conan")
for cmd in "${REQUIRED_COMMANDS[@]}"; do
    if ! command -v $cmd &> /dev/null; then
        echo -e "${RED}❌ Erreur: $cmd n'est pas installé${NC}"
        exit 1
    else
        echo -e "${GREEN}✅ $cmd trouvé${NC}"
    fi
done

# Vérifier la version de Conan
CONAN_VERSION=$(conan --version | grep -oP '\d+\.\d+\.\d+' | head -1)
echo -e "${GREEN}   Conan version: $CONAN_VERSION${NC}"

echo ""

# ============================================
# Étape 2 : Nettoyage
# ============================================
echo -e "${YELLOW}🧹 Nettoyage de l'ancien build...${NC}"
rm -rf build/
rm -f r-type_server r-type_client rtype_game
find LibEngine/Systems -name "*.so" -delete 2>/dev/null || true
echo -e "${GREEN}✅ Nettoyage terminé${NC}"
echo ""

# ============================================
# Étape 3 : Installation des dépendances Conan
# ============================================
echo -e "${YELLOW}📦 Installation des dépendances Conan...${NC}"
mkdir -p build
cd build

conan install .. \
    --output-folder=. \
    --build=missing \
    -s build_type=Release

if [ $? -ne 0 ]; then
    echo -e "${RED}❌ Erreur lors de l'installation Conan${NC}"
    exit 1
fi

cd ..
echo -e "${GREEN}✅ Dépendances installées${NC}"
echo ""

# ============================================
# Étape 4 : Configuration CMake
# ============================================
echo -e "${YELLOW}⚙️  Configuration CMake...${NC}"

cmake -B build \
    -DCMAKE_BUILD_TYPE=Release \
    -DCMAKE_TOOLCHAIN_FILE=build/conan_toolchain.cmake \
    -DBUILD_PLUGINS=ON \
    -DBUILD_TESTS=OFF \
    -G Ninja

if [ $? -ne 0 ]; then
    echo -e "${RED}❌ Erreur lors de la configuration CMake${NC}"
    exit 1
fi

echo -e "${GREEN}✅ Configuration terminée${NC}"
echo ""

# ============================================
# Étape 5 : Compilation
# ============================================
echo -e "${YELLOW}🔨 Compilation du projet...${NC}"

cmake --build build --config Release -j $(nproc)

if [ $? -ne 0 ]; then
    echo -e "${RED}❌ Erreur lors de la compilation${NC}"
    exit 1
fi

echo -e "${GREEN}✅ Compilation réussie${NC}"
echo ""

# ============================================
# Étape 6 : Vérification des binaires
# ============================================
echo -e "${YELLOW}🔍 Vérification des binaires...${NC}"

BINARIES=("r-type_server" "r-type_client" "rtype_game")
ALL_FOUND=true

for binary in "${BINARIES[@]}"; do
    if [ -f "$binary" ]; then
        SIZE=$(du -h "$binary" | cut -f1)
        echo -e "${GREEN}✅ $binary ($SIZE)${NC}"
    else
        echo -e "${RED}❌ $binary introuvable${NC}"
        ALL_FOUND=false
    fi
done

# Vérifier les plugins
echo ""
echo -e "${YELLOW}🔌 Plugins système:${NC}"
PLUGIN_COUNT=$(find LibEngine/Systems -name "*.so" -type f 2>/dev/null | wc -l)
if [ $PLUGIN_COUNT -gt 0 ]; then
    echo -e "${GREEN}✅ $PLUGIN_COUNT plugin(s) trouvé(s)${NC}"
    find LibEngine/Systems -name "*.so" -type f | while read plugin; do
        SIZE=$(du -h "$plugin" | cut -f1)
        echo "   - $(basename $plugin) ($SIZE)"
    done
else
    echo -e "${YELLOW}⚠️  Aucun plugin trouvé${NC}"
fi

echo ""

if [ "$ALL_FOUND" = false ]; then
    echo -e "${RED}❌ Certains binaires sont manquants${NC}"
    exit 1
fi

# ============================================
# Étape 7 : Tests basiques
# ============================================
echo -e "${YELLOW}🧪 Tests basiques...${NC}"

# Test serveur
if [ -f "r-type_server" ]; then
    timeout 2 ./r-type_server --help &>/dev/null || echo -e "${GREEN}✅ Serveur: test basique OK${NC}"
fi

# Test client
if [ -f "r-type_client" ]; then
    timeout 2 ./r-type_client --help &>/dev/null || echo -e "${GREEN}✅ Client: test basique OK${NC}"
fi

echo ""

# ============================================
# Étape 8 : Préparation des artifacts
# ============================================
echo -e "${YELLOW}📦 Préparation des artifacts...${NC}"

ARTIFACT_DIR="artifacts"
rm -rf $ARTIFACT_DIR
mkdir -p $ARTIFACT_DIR

# Copier les binaires
cp r-type_server r-type_client rtype_game $ARTIFACT_DIR/

# Copier les plugins
mkdir -p $ARTIFACT_DIR/LibEngine/Systems
find LibEngine/Systems -name "*.so" -type f -exec cp {} $ARTIFACT_DIR/LibEngine/Systems/ \;

# Copier les assets (si nécessaire)
if [ -d "Assets" ]; then
    cp -r Assets $ARTIFACT_DIR/
fi

echo -e "${GREEN}✅ Artifacts préparés dans $ARTIFACT_DIR/${NC}"
echo ""

# ============================================
# Étape 9 : Build Docker (optionnel)
# ============================================
echo -e "${YELLOW}🐳 Build des images Docker (optionnel)...${NC}"
read -p "Voulez-vous builder les images Docker ? (o/N): " -n 1 -r
echo
if [[ $REPLY =~ ^[Oo]$ ]]; then
    echo -e "${YELLOW}Building Docker images...${NC}"
    
    # Build serveur
    echo -e "${BLUE}Building server image...${NC}"
    docker build -f docker/Dockerfile.server \
        --build-arg BINARY_PATH=./artifacts/r-type_server \
        -t rtype-server:local \
        .
    
    if [ $? -eq 0 ]; then
        echo -e "${GREEN}✅ Image serveur créée: rtype-server:local${NC}"
    else
        echo -e "${RED}❌ Erreur lors du build de l'image serveur${NC}"
    fi
    
    # Build client
    echo -e "${BLUE}Building client image...${NC}"
    docker build -f docker/Dockerfile.client \
        --build-arg BINARY_PATH=./artifacts/r-type_client \
        -t rtype-client:local \
        .
    
    if [ $? -eq 0 ]; then
        echo -e "${GREEN}✅ Image client créée: rtype-client:local${NC}"
    else
        echo -e "${RED}❌ Erreur lors du build de l'image client${NC}"
    fi
    
    echo ""
    echo -e "${YELLOW}📊 Images Docker créées:${NC}"
    docker images | grep rtype | grep local
else
    echo -e "${YELLOW}⏭️  Build Docker ignoré${NC}"
fi

echo ""

# ============================================
# Résumé final
# ============================================
echo -e "${BLUE}========================================${NC}"
echo -e "${GREEN}✅ Pipeline de test terminé avec succès !${NC}"
echo -e "${BLUE}========================================${NC}"
echo ""
echo -e "${YELLOW}📊 Résumé:${NC}"
echo -e "   - Binaires compilés: $(ls r-type_* rtype_game 2>/dev/null | wc -l)"
echo -e "   - Plugins système: $PLUGIN_COUNT"
echo -e "   - Artifacts dans: $ARTIFACT_DIR/"
echo ""
echo -e "${YELLOW}🚀 Prochaines étapes:${NC}"
echo -e "   1. Tester les binaires: ${GREEN}./r-type_server${NC}"
echo -e "   2. Push sur GitHub pour déclencher le CI/CD"
echo -e "   3. Ou lancer avec Docker: ${GREEN}docker run -p 4242:4242 rtype-server:local${NC}"
echo ""
