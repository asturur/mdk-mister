#!/bin/bash
# Build the patch from the source directory without disturbing the upstream index.
set -euo pipefail
cd "$(dirname "$0")/.."
source scripts/versions.sh
test "$(git -C mdk-sdl rev-parse HEAD)" = "$MDK_REV" || { echo "Unexpected MDK base" >&2; exit 1; }
mkdir -p build
tmp=$(mktemp -d "$PWD/build/export.XXXXXX")
export GIT_INDEX_FILE="$tmp/index"
git -C mdk-sdl read-tree "$MDK_REV"
git -C mdk-sdl add -A -- src
git -C mdk-sdl diff --cached --check "$MDK_REV"
git -C mdk-sdl diff --cached --no-renames --no-color --no-ext-diff --full-index --binary "$MDK_REV" > "$tmp/mdk.patch"
test -s "$tmp/mdk.patch"
mv "$tmp/mdk.patch" patches/mdk-sdl.patch
git -C mdk-sdl diff --cached --stat "$MDK_REV"
