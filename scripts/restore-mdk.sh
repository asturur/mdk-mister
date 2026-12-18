#!/bin/bash
# Recover a local MDK development checkout without contacting the source remote.
set -euo pipefail
cd "$(dirname "$0")/.."
source scripts/versions.sh
if [ -e mdk-sdl ] || [ -L mdk-sdl ]; then
    echo "mdk-sdl already exists. Restore in a fresh checkout." >&2
    exit 1
fi
mkdir -p build
tmp=$(mktemp -d "$PWD/build/restore-mdk.XXXXXX")
git init -q "$tmp"
cp -R upstream/mdk-sdl/. "$tmp/"
git -C "$tmp" add -f -A
if [ "$(git -C "$tmp" write-tree)" != "$MDK_SNAPSHOT_TREE" ]; then
    echo "Upstream snapshot does not match the recorded tree. Inspect $tmp." >&2
    exit 1
fi
git -C "$tmp" -c user.name="MDK snapshot" -c user.email="snapshot@localhost" \
    -c commit.gpgsign=false commit -qm "MDK SDL build sources from $MDK_REV"
git -C "$tmp" apply "$PWD/patches/mdk-sdl.patch"
mv "$tmp" mdk-sdl
bash scripts/export-mdk.sh --check
