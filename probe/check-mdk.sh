#!/bin/bash
set -eu
cd "$(dirname "$0")/.."
export ZIG=${ZIG:-"$PWD/.tools/ziglang/zig"}
export ZIG_TARGET=arm-linux-gnueabihf.2.31
export ZIG_GLOBAL_CACHE_DIR="$PWD/build/zig-cache"
# Stage upstream's build inputs except shaders. Keep the icon for AppIconTests.
stage="$PWD/build/source"
mkdir -p "$stage"
for input in CMakeLists.txt cmake assets third_party src tests; do
    if [ ! -L "$stage/$input" ]; then ln -s "$PWD/mdk-sdl/$input" "$stage/$input"; fi
done
# SDL3 requests 64-bit time on 32-bit glibc. Bullseye lacks the time64 symbols.
cmake -S "$stage" -B build/armhf -G Ninja -DCMAKE_TOOLCHAIN_FILE="$PWD/probe/armhf.cmake" \
    -DCMAKE_C_FLAGS="-mcpu=cortex_a9 -U_TIME_BITS" -DCMAKE_BUILD_TYPE=Debug \
    -DMDK_STATIC_SDL=ON -DMDK_PLATFORM=linux-armhf -DSDL_UNIX_CONSOLE_BUILD=ON \
    -DSDL_HIDAPI=OFF -DSDL_X11=OFF -DSDL_WAYLAND=OFF -DSDL_KMSDRM=OFF \
    -DSDL_VULKAN=OFF -DSDL_OPENGL=OFF -DSDL_OPENGLES=OFF \
    -DCMAKE_DISABLE_FIND_PACKAGE_PkgConfig=TRUE
cmake --build build/armhf -j 6 --target mdk mdk_core_tests mdk_formats_tests mdk_game_tests
