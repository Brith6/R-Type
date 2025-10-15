#!/bin/bash
# Minimal R-Type build script

set -e

# Install system dependencies
if command -v apt-get >/dev/null 2>&1; then
    echo "Installing system dependencies (Ubuntu/Debian)..."
    sudo apt update --allow-releaseinfo-change 2>/dev/null || \
    sudo apt update -o Acquire::AllowInsecureRepositories=true 2>/dev/null || \
    sudo apt update 2>/dev/null || true
    
    # Base dependencies + all X11/Xorg libraries required by Conan
    sudo apt install -y cmake g++ libudev-dev libgl-dev \
        libx11-dev libx11-xcb-dev libfontenc-dev libice-dev libsm-dev libxau-dev libxaw7-dev \
        libxcomposite-dev libxcursor-dev libxdamage-dev libxrandr-dev libxi-dev libxinerama-dev \
        libxkbfile-dev libxmu-dev libxmuu-dev libxpm-dev libxres-dev libxss-dev libxt-dev \
        libxtst-dev libxv-dev libxxf86vm-dev libxcb-glx0-dev libxcb-render0-dev \
        libxcb-render-util0-dev libxcb-xkb-dev libxcb-icccm4-dev libxcb-image0-dev \
        libxcb-keysyms1-dev libxcb-randr0-dev libxcb-shape0-dev libxcb-sync-dev \
        libxcb-xfixes0-dev libxcb-xinerama0-dev libxcb-dri3-dev uuid-dev libxcb-cursor-dev \
        libxcb-dri2-0-dev libxcb-present-dev libxcb-composite0-dev libxcb-ewmh-dev \
        libxcb-res0-dev libxcb-util-dev libxcb-util0-dev 2>/dev/null || \
    sudo apt install -y --allow-unauthenticated cmake g++ libudev-dev libgl-dev \
        libx11-dev libx11-xcb-dev libfontenc-dev libice-dev libsm-dev libxau-dev libxaw7-dev \
        libxcomposite-dev libxcursor-dev libxdamage-dev libxrandr-dev libxi-dev libxinerama-dev \
        libxkbfile-dev libxmu-dev libxmuu-dev libxpm-dev libxres-dev libxss-dev libxt-dev \
        libxtst-dev libxv-dev libxxf86vm-dev libxcb-glx0-dev libxcb-render0-dev \
        libxcb-render-util0-dev libxcb-xkb-dev libxcb-icccm4-dev libxcb-image0-dev \
        libxcb-keysyms1-dev libxcb-randr0-dev libxcb-shape0-dev libxcb-sync-dev \
        libxcb-xfixes0-dev libxcb-xinerama0-dev libxcb-dri3-dev uuid-dev libxcb-cursor-dev \
        libxcb-dri2-0-dev libxcb-present-dev libxcb-composite0-dev libxcb-ewmh-dev \
        libxcb-res0-dev libxcb-util-dev libxcb-util0-dev 2>/dev/null || \
    echo "Warning: Some system packages might be missing. Continuing anyway..."
elif command -v dnf >/dev/null 2>&1; then
    echo "Installing system dependencies (Fedora)..."
    sudo dnf install -y cmake gcc-c++ systemd-devel mesa-libGL-devel libX11-devel libXrandr-devel libXi-devel || \
    echo "Warning: Some system packages might be missing. Continuing anyway..."
fi

# Check and install tools
command -v cmake >/dev/null 2>&1 || { echo "Installing cmake..."; sudo dnf install -y cmake || sudo apt install -y cmake; }
command -v conan >/dev/null 2>&1 || { 
    echo "Installing conan..."; 
    # Try pipx first (recommended for Ubuntu 23.04+)
    if command -v pipx >/dev/null 2>&1; then
        pipx install conan && pipx ensurepath
    else
        # Try pip3 with --break-system-packages (Ubuntu/Debian)
        pip3 install conan --break-system-packages 2>/dev/null || \
        # Try regular pip3 (older systems)
        pip3 install conan 2>/dev/null || \
        # Install pipx and use it
        (sudo apt install -y pipx || sudo dnf install -y pipx) && pipx install conan && pipx ensurepath
    fi
    conan profile detect --force
}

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
