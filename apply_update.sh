#!/bin/bash
# Apply ALL updates (Steps 10-13) from _update/ to project
set -e
cd "$(dirname "$0")"

echo "=== Applying Steps 10-13 updates ==="

# Overwrite existing files
cp -fv _update/engine/include/engine/Engine.hpp       engine/include/engine/Engine.hpp
cp -fv _update/engine/include/engine/ecs/Scene.hpp    engine/include/engine/ecs/Scene.hpp
cp -fv _update/engine/src/ecs/Scene.cpp               engine/src/ecs/Scene.cpp
cp -fv _update/engine/CMakeLists.txt                  engine/CMakeLists.txt
cp -fv _update/game/src/main.cpp                      game/src/main.cpp

# Create dirs
mkdir -p assets/scenes assets/audio

echo ""
echo "=== Files applied! Rebuilding... ==="

rm -rf build
mkdir build && cd build
cmake ..
cmake --build .

echo ""
echo "=== BUILD COMPLETE ==="
echo "Run: ./build/bin/game"
echo "  F1 = toggle Editor/Standalone mode"
echo "  WASD = move, Space = jump, R = restart"
