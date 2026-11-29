#!/usr/bin/env bash
# Builds a statically linked VoronoyDiagram.exe with MSYS2's qt6-static package and runs the tests.
# Run it from the repository root in an MSYS2 MinGW shell (UCRT64 or MINGW64).
# Usage: build-static.sh [build-dir]
set -euo pipefail

build_dir=${1:-build-static}
qt_prefix="${MINGW_PREFIX:?run this script in an MSYS2 MinGW shell}/qt6-static"

# VORONOY_PREFER_STATIC_LIBRARIES and pkg-config --static make CMake find the static archives of
# Qt's dependencies (zlib, libpng, freetype, ...) with their own dependencies. -static links
# libgcc, libstdc++, winpthread and every other MinGW library statically; -s strips the symbols,
# which shrinks the executable considerably.
export PKG_CONFIG_ARGN=--static
cmake -S . -B "$build_dir" -G Ninja \
    -DCMAKE_BUILD_TYPE=Release \
    -DCMAKE_PREFIX_PATH="$qt_prefix" \
    -DVORONOY_PREFER_STATIC_LIBRARIES=ON \
    -DCMAKE_EXE_LINKER_FLAGS="-static -static-libgcc -static-libstdc++ -s"
cmake --build "$build_dir" --parallel
ctest --test-dir "$build_dir" --output-on-failure

ls -l "$build_dir"/*.exe
