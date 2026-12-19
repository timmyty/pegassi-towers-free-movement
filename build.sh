#!/bin/sh
# Builds SprintJumpMantle.asi (VISE plugin) with MinGW-w64 (Linux, WSL or MSYS2).
set -e
x86_64-w64-mingw32-g++ -std=c++17 -O2 -shared -static -s -o SprintJumpMantle.asi src/SprintJumpMantle.cpp -luser32 -lwinmm
echo "built SprintJumpMantle.asi"
