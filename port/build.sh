#!/bin/bash
set -eu
cd "$(dirname "$0")/.."
export ZIG=${ZIG:-"$PWD/.tools/ziglang/zig"}
export ZIG_TARGET=arm-linux-gnueabihf.2.31
export ZIG_GLOBAL_CACHE_DIR="$PWD/build/zig-cache"
cmake -S port -B build/video -G Ninja -DCMAKE_TOOLCHAIN_FILE="$PWD/probe/armhf.cmake" -DCMAKE_BUILD_TYPE=Release
cmake --build build/video -j 6
