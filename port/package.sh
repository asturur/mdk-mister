#!/bin/bash
set -eu
cd "$(dirname "$0")/.."
sdk=$PWD/.tools/pinedra-sdk-0.5.81
bash port/build.sh
out=$(mktemp -d "$PWD/build/card.XXXXXX")
app=$out/mdk-video
mkdir -p "$app/core" "$app/lib" "$out/Scripts"
cp "$sdk/core/Pinedra SDK.rbf" "$app/core/MDK Video.rbf"
cp "$sdk/lib/libSDL2-2.0.so.0" "$sdk/lib/libGL.so.1" "$app/lib/"
cp "$sdk/standalone/launcher.sh" "$sdk/VERSIONS" "$app/"
cp build/video/video-test "$app/"
cp port/run.sh "$app/hdmi.sh"
cp port/run.sh "$app/crt.sh"
printf '%s\n' 'MDK Video HDMI|hdmi.sh' 'MDK Video CRT|crt.sh' > "$app/launcher.txt"
sed -e 's|^PORT_DIR=.*|PORT_DIR=/media/fat/mdk-video|' \
    -e 's|^CORE=.*|CORE="mdk-video/core/MDK Video"|' \
    -e 's|^MENU_DIR=.*|MENU_DIR="/media/fat/_Other"|' \
    -e 's@^SHORTCUTS=.*@SHORTCUTS=("MDK Video HDMI\|MDK Video HDMI" "MDK Video CRT\|MDK Video CRT")@' \
    "$sdk/standalone/setup.sh" > "$out/Scripts/mdk_video_setup.sh"
cp port/CARD.txt "$app/README.txt"
chmod +x "$app/"*.sh "$app/video-test" "$out/Scripts/mdk_video_setup.sh"
for script in "$app/"*.sh "$out/Scripts/mdk_video_setup.sh"; do bash -n "$script"; done
grep -qF '"MDK Video CRT|MDK Video CRT"' "$out/Scripts/mdk_video_setup.sh"
(cd "$out" && zip -qr card.zip Scripts mdk-video)
mv "$out/card.zip" build/mdk-video.zip
printf 'Card folder %s\n' "$out"
