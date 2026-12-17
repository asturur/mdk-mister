#!/bin/bash
set -eu
cd "$(dirname "$0")/.."
bash port/build-game.sh
sdk=$PWD/.tools/pinedra-sdk-0.5.81
out=$(mktemp -d "$PWD/build/mdk-card.XXXXXX")
app=$out/mdk
mkdir -p "$app/core" "$app/lib" "$out/_Other" "$out/Scripts"
cp "$sdk/core/Pinedra SDK.rbf" "$app/core/PinedraMDK.rbf"
cp "$sdk/lib/libSDL2-2.0.so.0" "$sdk/lib/libGL.so.1" "$app/lib/"
cp "$sdk/standalone/launcher.sh" "$sdk/VERSIONS" "$app/"
cp build/game/mdk-mister "$app/"
cp port/GAME.txt "$app/README.txt"
cp mdk-sdl/LICENSE "$app/MDK-SDL-LICENSE.txt"
cp pinedra-gpu/COPYING pinedra-gpu/COPYING.LESSER "$app/"
for mode in hdmi crt; do
    name="MDK $(echo "$mode" | tr '[:lower:]' '[:upper:]')"
    cp port/run-game.sh "$app/$mode.sh"
    printf '%s|%s.sh\n' "$name" "$mode" >> "$app/launcher.txt"
    printf '<mistergamedescription>\n  <rbf>mdk/core/PinedraMDK</rbf>\n  <setname same_dir="1">%s</setname>\n</mistergamedescription>\n' "$name" > "$out/_Other/$name.mgl"
done
printf '%s\n' '#!/bin/bash' 'exec /media/fat/mdk/launcher.sh' > "$out/Scripts/MDK_Launcher.sh"
chmod +x "$app/"*.sh "$app/mdk-mister" "$out/Scripts/MDK_Launcher.sh"
for script in "$app/"*.sh "$out/Scripts/MDK_Launcher.sh"; do bash -n "$script"; done
(cd "$out" && zip -qr card.zip Scripts _Other mdk)
mv "$out/card.zip" build/mdk-mister.zip
echo "$out" > build/game-card.path
echo "$out"
