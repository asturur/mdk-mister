#!/bin/bash
set -eu
cd "$(dirname "$0")/.."
export ZIG=${ZIG:-"$PWD/.tools/ziglang/zig"}
export ZIG_TARGET=arm-linux-gnueabihf.2.31
export ZIG_GLOBAL_CACHE_DIR="$PWD/build/zig-cache"
cmake -S port -B build/game -G Ninja -DCMAKE_TOOLCHAIN_FILE="$PWD/probe/armhf.cmake" \
    -DCMAKE_BUILD_TYPE=Release -DMDK_BUILD_GAME=ON
cmake --build build/game -j "${JOBS:-6}" --target mdk-mister mdk-capture mdk-test-pad mdk-test-audio
