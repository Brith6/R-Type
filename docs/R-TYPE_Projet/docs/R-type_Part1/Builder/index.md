# BUILD SYSTEM
# 📚 R-Type - Guide de Build

<!-- > **Note** : Pour la documentation complète du code (API, classes, etc.), générez la documentation Doxygen avec `doxygen Doxyfile` après avoir suivi ce guide. -->

## 📖 Table des matières

1. [Prérequis](#-prérequis)
2. [Compilation sur Linux](#-compilation-sur-linux)
3. [Compilation sur Windows](#-compilation-sur-windows)
4. [Problèmes courants](#-problèmes-courants)
5. [Générer la documentation Doxygen](#-générer-la-documentation-doxygen)
6. [Résumé des commandes](#-résumé-des-commandes)
---

## 🔧 Prérequis

### Outils nécessaires (Linux et Windows)

- **CMake** 3.16 ou supérieur
- **Compilateur C++17** :
  - Linux : GCC 11+ ou Clang 10+
  - Windows : Visual Studio 2019+ ou MinGW-w64
- **Python 3** (pour Conan)
- **Conan 2.0+** (gestionnaire de dépendances)

### Installation de Conan

```bash
# Linux et Windows
pip install conan

# Créer le profil par défaut
conan profile detect --force
```

---

## 🐧 Compilation sur Linux

### Option 1 : Fedora / Red Hat / CentOS

#### 1. Installer les dépendances système

```bash
# Outils de développement
sudo dnf install -y cmake gcc g++ python3-pip

# Dépendances X11/OpenGL pour SFML
sudo dnf install -y libfontenc-devel libXaw-devel libXcomposite-devel \
    libXdmcp-devel libXtst-devel libxkbfile-devel libXres-devel \
    libXScrnSaver-devel xcb-util-wm-devel xcb-util-keysyms-devel \
    xcb-util-renderutil-devel libXdamage-devel libXv-devel \
    xcb-util-devel libuuid-devel xcb-util-cursor-devel

# Installer Conan
pip3 install conan
conan profile detect --force
```

#### 2. Compiler le projet

```bash
# Cloner le projet
git clone https://github.com/EpitechPGE3-2025/G-CPP-500-COT-5-1-rtype-2.git
cd G-CPP-500-COT-5-1-rtype-2

# Créer le dossier de build
mkdir build && cd build

# Installer les dépendances C++ avec Conan
conan install .. --output-folder=. --build=missing

# Configurer CMake
cmake .. -DCMAKE_TOOLCHAIN_FILE=conan_toolchain.cmake -DCMAKE_BUILD_TYPE=Release

# Compiler
cmake --build . --parallel

# Exécuter
./bin/r-type_client
```

### Option 2 : Ubuntu / Debian

#### 1. Installer les dépendances système

```bash
# Outils de développement
sudo apt update
sudo apt install -y cmake gcc g++ python3-pip

# Dépendances X11/OpenGL pour SFML
sudo apt install -y libx11-dev libxrandr-dev libxcursor-dev \
    libxi-dev libudev-dev libgl1-mesa-dev libopenal-dev \
    libflac-dev libvorbis-dev

# Installer Conan
pip3 install conan
conan profile detect --force
```

#### 2. Compiler le projet

```bash
# Cloner le projet
git clone https://github.com/EpitechPGE3-2025/G-CPP-500-COT-5-1-rtype-2.git
cd G-CPP-500-COT-5-1-rtype-2

# Créer le dossier de build
mkdir build && cd build

# Installer les dépendances C++ avec Conan
conan install .. --output-folder=. --build=missing

# Configurer CMake
cmake .. -DCMAKE_TOOLCHAIN_FILE=conan_toolchain.cmake -DCMAKE_BUILD_TYPE=Release

# Compiler
cmake --build . --parallel

# Exécuter
./bin/r-type_client
```

---

## 🪟 Compilation sur Windows

### Option 1 : Visual Studio 2019/2022

#### 1. Prérequis

Installez dans l'ordre :
1. **Visual Studio 2019 ou 2022** avec "Développement Desktop C++"
2. **CMake** : https://cmake.org/download/ (cocher "Add to PATH")
3. **Python 3** : https://www.python.org/downloads/ (cocher "Add to PATH")
4. **Git** : https://git-scm.com/downloads

#### 2. Installer Conan

Ouvrez **PowerShell** ou **CMD** :

```cmd
pip install conan
conan profile detect --force
```

#### 3. Compiler le projet

Ouvrez **PowerShell** ou **CMD** :

```cmd
# Cloner le projet
git clone https://github.com/EpitechPGE3-2025/G-CPP-500-COT-5-1-rtype-2.git
cd G-CPP-500-COT-5-1-rtype-2

# Créer le dossier de build
mkdir build
cd build

# Installer les dépendances C++
conan install .. --output-folder=. --build=missing

# Configurer CMake
cmake .. -DCMAKE_TOOLCHAIN_FILE=conan_toolchain.cmake

# Compiler (mode Release)
cmake --build . --config Release

# Exécuter
.\bin\Release\r-type_client.exe
```

### Option 2 : MinGW (GCC sur Windows)

#### 1. Prérequis

Installez dans l'ordre :
1. **MinGW-w64** : https://www.mingw-w64.org/downloads/
2. **CMake** : https://cmake.org/download/
3. **Python 3** : https://www.python.org/downloads/
4. **Git** : https://git-scm.com/downloads

**Important** : Ajoutez MinGW au PATH (ex: `C:\mingw64\bin`)

#### 2. Installer Conan

```cmd
pip install conan
conan profile detect --force
```

#### 3. Compiler le projet

```cmd
# Cloner le projet
git clone https://github.com/EpitechPGE3-2025/G-CPP-500-COT-5-1-rtype-2.git
cd G-CPP-500-COT-5-1-rtype-2

# Créer le dossier de build
mkdir build
cd build

# Installer les dépendances C++
conan install .. --output-folder=. --build=missing -s compiler=gcc

# Configurer CMake avec MinGW
cmake .. -DCMAKE_TOOLCHAIN_FILE=conan_toolchain.cmake -G "MinGW Makefiles"

# Compiler
cmake --build . --parallel

# Exécuter
.\bin\r-type_client.exe
```

---

## 🐛 Problèmes courants

### Linux

#### Erreur : "Cannot find SFML"

**Solution** : Réinstallez les dépendances Conan

```bash
cd build
rm -rf *
conan install .. --output-folder=. --build=missing
cmake .. -DCMAKE_TOOLCHAIN_FILE=conan_toolchain.cmake -DCMAKE_BUILD_TYPE=Release
cmake --build .
```

#### Erreur : "xorg/system: System requirements missing"

**Solution** : Installez les dépendances X11 manquantes

```bash
# Fedora
sudo dnf install -y xcb-util-devel xcb-util-cursor-devel

# Ubuntu
sudo apt install -y libxcb-util-dev
```

#### Erreur : "profile not found"

**Solution** :

```bash
conan profile detect --force
```

### Windows

#### Erreur : "CMake not found"

**Solution** : Vérifiez que CMake est dans le PATH

```cmd
# Tester
cmake --version

# Si erreur, réinstallez CMake et cochez "Add to PATH"
```

#### Erreur : "compiler not supported"

**Solution avec Visual Studio** :

```cmd
# Vérifier que vous avez Visual Studio installé
# Ouvrir "Developer Command Prompt for VS 2022"
# Puis relancer les commandes de build
```

**Solution avec MinGW** :

```cmd
# Vérifier que MinGW est dans le PATH
gcc --version

# Ajouter au PATH si nécessaire
set PATH=C:\mingw64\bin;%PATH%
```

#### Erreur : "LNK2001: unresolved external symbol"

**Solution** : Nettoyez et recompilez

```cmd
cd build
rmdir /s /q *
conan install .. --output-folder=. --build=missing
cmake .. -DCMAKE_TOOLCHAIN_FILE=conan_toolchain.cmake
cmake --build . --config Release
```

---

## 📚 Générer la documentation Doxygen

### Installation de Doxygen

**Linux (Fedora)** :
```bash
sudo dnf install -y doxygen graphviz
```

**Linux (Ubuntu/Debian)** :
```bash
sudo apt install -y doxygen graphviz
```

**Windows** :
1. Télécharger : https://www.doxygen.nl/download.html
2. Installer (GUI ou binaire)
3. Télécharger Graphviz : https://graphviz.org/download/

### Générer la documentation

**Linux** :
```bash
# Depuis la racine du projet
doxygen Doxyfile

# Ouvrir dans le navigateur
xdg-open docs/html/index.html
```

**Windows** :
```cmd
# Depuis la racine du projet
doxygen Doxyfile

# Ouvrir dans le navigateur
start docs\html\index.html
```

La documentation générée inclut :
- **API complète** de toutes les classes
- **Diagrammes UML** des classes
- **Graphes de dépendances**
- **Call graphs** (qui appelle quoi)
- **Code source** annoté et navigable

---

## 📝 Résumé des commandes

### Linux (Fedora)

```bash
# Installation
sudo dnf install -y cmake gcc g++ python3-pip
pip3 install conan && conan profile detect --force

# Build
mkdir build && cd build
conan install .. --output-folder=. --build=missing
cmake .. -DCMAKE_TOOLCHAIN_FILE=conan_toolchain.cmake -DCMAKE_BUILD_TYPE=Release
cmake --build . --parallel
./bin/r-type_client
```

### Linux (Ubuntu)

```bash
# Installation
sudo apt install -y cmake gcc g++ python3-pip
pip3 install conan && conan profile detect --force

# Build
mkdir build && cd build
conan install .. --output-folder=. --build=missing
cmake .. -DCMAKE_TOOLCHAIN_FILE=conan_toolchain.cmake -DCMAKE_BUILD_TYPE=Release
cmake --build . --parallel
./bin/r-type_client
```

### Windows (Visual Studio)

```cmd
REM Installation
pip install conan
conan profile detect --force

REM Build
mkdir build && cd build
conan install .. --output-folder=. --build=missing
cmake .. -DCMAKE_TOOLCHAIN_FILE=conan_toolchain.cmake
cmake --build . --config Release
.\bin\Release\r-type_client.exe
```

### Windows (MinGW)

```cmd
REM Installation
pip install conan
conan profile detect --force

REM Build
mkdir build && cd build
conan install .. --output-folder=. --build=missing -s compiler=gcc
cmake .. -DCMAKE_TOOLCHAIN_FILE=conan_toolchain.cmake -G "MinGW Makefiles"
cmake --build . --parallel
.\bin\r-type_client.exe
```

---

**Pour plus de détails sur l'architecture du code, générez la documentation Doxygen.**