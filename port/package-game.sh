#!/bin/bash
set -eu
cd "$(dirname "$0")/.."
bash scripts/export-mdk.sh --check
bash port/build-game.sh
sdk=$PWD/.tools/pinedra-sdk-0.5.81
out=$(mktemp -d "$PWD/build/mdk-card.XXXXXX")
app=$out/mdk
mkdir -p "$app/core" "$app/lib" "$out/_Other"
cp "$sdk/core/Pinedra SDK.rbf" "$app/core/PinedraMDK.rbf"
cp "$sdk/lib/libSDL2-2.0.so.0" "$sdk/lib/libGL.so.1" "$app/lib/"
cp port/start-game.sh "$sdk/VERSIONS" "$app/"
cp build/game/mdk-mister "$app/"
cp port/GAME.txt "$app/README.txt"
cp mdk-sdl/LICENSE "$app/MDK-SDL-LICENSE.txt"
cp pinedra-gpu/COPYING pinedra-gpu/COPYING.LESSER "$app/"
for mode in hdmi crt; do
    name="MDK $(echo "$mode" | tr '[:lower:]' '[:upper:]')"
    cp port/run-game.sh "$app/$mode.sh"
    printf '<mistergamedescription>\n  <rbf>mdk/core/PinedraMDK</rbf>\n  <setname same_dir="1">%s</setname>\n</mistergamedescription>\n' "$name" > "$out/_Other/$name.mgl"
done
chmod +x "$app/"*.sh "$app/mdk-mister"
for script in "$app/"*.sh; do bash -n "$script"; done
(cd "$out" && zip -qr card.zip _Other mdk)
mv "$out/card.zip" build/mdk-mister.zip
echo "$out" > build/game-card.path
echo "$out"
