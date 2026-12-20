#!/bin/bash
# Export or verify the MDK inputs without disturbing the upstream index.
set -euo pipefail
cd "$(dirname "$0")/.."
source scripts/versions.sh
if [[ $# -gt 1 || ( $# -eq 1 && $1 != --check ) ]]; then
    echo "Usage: bash scripts/export-mdk.sh [--check]" >&2
    exit 2
fi
base=$(git -C mdk-sdl rev-parse HEAD)
if [[ $(git -C mdk-sdl branch --show-current) == pinedra-mister ]] &&
   git -C mdk-sdl merge-base --is-ancestor "$MDK_REV" HEAD; then
    base=$MDK_REV
fi
if [[ $base != $MDK_REV && $(git -C mdk-sdl rev-parse 'HEAD^{tree}') != "$MDK_SNAPSHOT_TREE" ]]; then
    echo "Unexpected MDK base" >&2
    exit 1
fi
# These are the upstream paths used by the cross-compiler, game and package.
inputs=(src cmake third_party assets/icon.png LICENSE)
patch="$PWD/patches/mdk-sdl.patch"
mkdir -p build
tmp=$(mktemp -d "$PWD/build/export.XXXXXX")
trap 'rm -f "$tmp/index" "$tmp/mdk.patch"; rmdir "$tmp"' EXIT
export GIT_INDEX_FILE="$tmp/index"
git -C mdk-sdl read-tree "$base"
if [[ ${1:-} == --check ]]; then
    # Compare trees, so different Git diff formatting cannot cause a mismatch.
    # Add from disk to include new files, which a plain git diff would miss.
    git -C mdk-sdl apply --cached "$patch"
    expected=$(git -C mdk-sdl write-tree)
    git -C mdk-sdl add -A -- "${inputs[@]}"
    if ! git -C mdk-sdl diff --cached --name-status --exit-code "$expected"; then
        echo "MDK build inputs differ from patches/mdk-sdl.patch." >&2
        echo "For intentional edits, run bash scripts/export-mdk.sh and commit the reviewed patch." >&2
        exit 1
    fi
    echo "MDK build inputs match the pinned source plus patch"
    exit 0
fi
git -C mdk-sdl add -A -- "${inputs[@]}"
git -C mdk-sdl diff --cached --check "$base"
git -C mdk-sdl diff --cached --no-renames --no-color --no-ext-diff --full-index --binary "$base" > "$tmp/mdk.patch"
test -s "$tmp/mdk.patch"
mv "$tmp/mdk.patch" "$patch"
git -C mdk-sdl diff --cached --stat "$base"
