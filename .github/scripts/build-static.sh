#!/usr/bin/env bash
# Builds a statically linked VoronoyDiagram.exe with MSYS2's qt6-static package and runs the tests.
# Run it from the repository root in an MSYS2 MinGW shell (UCRT64 or MINGW64).
# Usage: build-static.sh [build-dir]
set -euo pipefail

build_dir=${1:-build-static}
qt_prefix="${MINGW_PREFIX:?run this script in an MSYS2 MinGW shell}/qt6-static"

# VORONOY_PREFER_STATIC_LIBRARIES and pkg-config --static make CMake find the static archives of
# Qt's dependencies (zlib, libpng, freetype, ...) with their own dependencies. harfbuzz's CMake
# package names its DLL import library, so Qt is made to find harfbuzz with find_library instead. -static links
# libgcc, libstdc++, winpthread and every other MinGW library statically; --gc-sections drops
# unreferenced code and -s strips the symbols, which shrinks the executable considerably.
export PKG_CONFIG_ARGN=--static
# Dependencies of the static archives that Qt's CMake files do not list: freetype and harfbuzz need
# each other, brotli, bzip2, graphite2 and GLib; OpenSSL's libcrypto needs Winsock, CryptoAPI and
# BCrypt. They go at the end of the link line, followed by CMake's default Windows libraries, which
# this variable replaces.
extra_libraries="-lharfbuzz -lfreetype -lharfbuzz -lgraphite2 -lglib-2.0 -lintl -liconv -lpcre2-8"
extra_libraries+=" -lbrotlidec -lbrotlicommon -lbz2 -lusp10 -lrpcrt4 -lwinmm -lshlwapi"
extra_libraries+=" -lws2_32 -lcrypt32 -lbcrypt"
extra_libraries+=" -lkernel32 -luser32 -lgdi32 -lwinspool -lshell32 -lole32 -loleaut32 -luuid -lcomdlg32 -ladvapi32"
cmake -S . -B "$build_dir" -G Ninja \
    -DCMAKE_BUILD_TYPE=Release \
    -DCMAKE_PREFIX_PATH="$qt_prefix" \
    -DVORONOY_PREFER_STATIC_LIBRARIES=ON \
    -DCMAKE_DISABLE_FIND_PACKAGE_harfbuzz=ON \
    -DCMAKE_CXX_STANDARD_LIBRARIES="$extra_libraries" \
    -DCMAKE_EXE_LINKER_FLAGS="-static -static-libgcc -static-libstdc++ -Wl,--gc-sections -s"
cmake --build "$build_dir" --parallel
ctest --test-dir "$build_dir" --output-on-failure

ls -l "$build_dir"/*.exe
