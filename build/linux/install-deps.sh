#!/usr/bin/env bash
# Installs the compiler, CMake and the system libraries raylib needs.
# Supports apt (Debian/Ubuntu), dnf (Fedora) and pacman (Arch).

set -euo pipefail

SUDO=""
[[ $EUID -ne 0 ]] && SUDO="sudo"

if command -v apt-get >/dev/null; then
    $SUDO apt-get update
    $SUDO apt-get install -y build-essential cmake ninja-build git \
        libasound2-dev libx11-dev libxrandr-dev libxi-dev libxcursor-dev libxinerama-dev \
        libgl1-mesa-dev libglu1-mesa-dev libwayland-dev libxkbcommon-dev
elif command -v dnf >/dev/null; then
    $SUDO dnf install -y gcc-c++ cmake ninja-build git \
        alsa-lib-devel libX11-devel libXrandr-devel libXi-devel libXcursor-devel libXinerama-devel \
        mesa-libGL-devel mesa-libGLU-devel wayland-devel libxkbcommon-devel
elif command -v pacman >/dev/null; then
    $SUDO pacman -S --needed --noconfirm base-devel cmake ninja git \
        alsa-lib libx11 libxrandr libxi libxcursor libxinerama mesa glu wayland libxkbcommon
else
    echo "error: unknown package manager. Install manually: C++ compiler, cmake, git," >&2
    echo "       and the X11/OpenGL/ALSA development packages." >&2
    exit 1
fi

echo "==> OK: dependencies installed"
