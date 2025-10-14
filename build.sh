#!/bin/bash
# Minimal R-Type build script

set -e

# Check and install tools
command -v cmake >/dev/null 2>&1 || { echo "Installing cmake..."; sudo dnf install -y cmake || sudo apt install -y cmake; }
command -v conan >/dev/null 2>&1 || { echo "Installing conan..."; pip3 install conan && conan profile detect --force; }

# Install system dependencies
if command -v apt >/dev/null 2>&1; then
    sudo apt update --allow-releaseinfo-change 2>/dev/null || sudo apt update -o Acquire::AllowInsecureRepositories=true 2>/dev/null || true
    sudo apt install -y libudev-dev libgl-dev libx11-dev libxrandr-dev libxi-dev 2>/dev/null || \
        sudo apt install -y --allow-unauthenticated libudev-dev libgl-dev libx11-dev libxrandr-dev libxi-dev || \
        echo "Warning: Some packages may not have been installed. Continuing anyway..."
elif command -v dnf >/dev/null 2>&1; then
    sudo dnf install -y systemd-devel mesa-libGL-devel libX11-devel libXrandr-devel libXi-devel
fi

# Ensure conan profile exists
conan profile detect --force >/dev/null 2>&1 || true

# Build
case "$1" in
    clean)
        rm -rf build/ r-type_server r-type_client rtype_game
        find LibEngine -name "*.so" -delete 2>/dev/null || true
        ;;
    *)
        conan install . -of=build --build=missing
        cmake -S . -B build -DCMAKE_TOOLCHAIN_FILE=build/build/Release/generators/conan_toolchain.cmake -DCMAKE_BUILD_TYPE=Release
        cmake --build build -j$(nproc)
        ;;
esac
