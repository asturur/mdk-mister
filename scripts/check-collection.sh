#!/bin/bash
# Compare the actual Collection patch against our standalone build inputs, offline.
set -euo pipefail
cd "$(dirname "$0")/.."
source scripts/versions.sh
root=$PWD
mkdir -p build
work=$(mktemp -d "$root/build/check-collection.XXXXXX")
trap 'rm -rf "$work"' EXIT
export GIT_CEILING_DIRECTORIES="$root/build"
cd "$work"
git apply --no-index --whitespace=nowarn --include='ports/mdk/*' "$root/release/pinedra-collection.patch"
grep -Fx "PIN=$MDK_REV" ports/mdk/build.sh
grep -F 'git clone ' ports/mdk/build.sh | grep -F -- "--branch main --single-branch --no-checkout https://github.com/$MDK_REPO.git "
for row in '+| MDK |' '+| [MDK](mdk/)'; do
    grep -F "$row" "$root/release/pinedra-collection.patch" |
        grep -F 'github.com/nautilusbits/mdk-sdl' | grep -F "github.com/$MDK_REPO"
done
grep -Eq "^\+ +\"https://github.com/$MDK_REPO\" }," "$root/release/pinedra-collection.patch"
for file in ports/mdk/*.sh; do bash -n "$file"; done
test -x ports/mdk/build.sh && test -x ports/mdk/run.sh
cp -R "$root/upstream/mdk-sdl" engine
cp -R engine expected
(cd expected && git apply --no-index --whitespace=error "$root/patches/mdk-sdl.patch")
cp "$root"/port/{Renderer,Window}.Pinedra.cpp "$root/port/PinedraPad.h" expected/
for file in "$work"/ports/mdk/*.patch; do
    (cd engine && git apply --no-index --whitespace=error "$file")
done
diff -qr expected engine
echo "Collection and standalone builds use identical patched MDK sources"
