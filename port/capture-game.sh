#!/bin/bash
set -eu
cd "$(dirname "$0")/.."
root=$PWD
mkdir -p build/capture
capture=$(mktemp -d "$root/build/capture/game.XXXXXX")
echo "$capture"
if [ "$#" -eq 0 ]; then set -- --level=7 --wait=1; fi
docker run --rm --ulimit core=0 --platform linux/arm/v7 --network none --tmpfs /tmp \
   -v "$root/build/game:/bin-mdk:ro" -v "$root/.tools/pinedra-sdk-0.5.81/lib:/sdk:ro" \
   -v "${MDK_DATA_DIR:-$root/game-data}:/data:ro" -v "$capture:/capture" -w /tmp \
   -e LD_LIBRARY_PATH=/sdk -e LD_BIND_NOW=1 -e MDK_DATA_DIR=/data -e MDK_USER_DIR=/tmp/user \
   -e BILINEAR="${MDK_CAPTURE_BILINEAR:-False}" -e MIPMAPS="${MDK_CAPTURE_MIPMAPS:-False}" \
   -e PND_MODE="${MDK_HDMI_MODE:-800x600}" -e MDK_CAPTURE_DIR=/capture debian:bullseye-slim sh -ec '
   /bin-mdk/mdk-mister --help >/dev/null
   mkdir -p "$MDK_USER_DIR"
   printf "bilinear=%s\nmipmaps=%s\n" "$BILINEAR" "$MIPMAPS" > "$MDK_USER_DIR/settings.cfg"
   exec /bin-mdk/mdk-capture --mute --original --hidden --size="$PND_MODE" --screenshot=/tmp/frame.bmp "$@"' sh "$@" \
   > "$capture/game.log" 2>&1 || { tail -20 "$capture/game.log"; exit 1; }
tail -10 "$capture/game.log"
grep -q 'unsupported=0 dropped=0 overflow=0' "$capture/game.log"
python3 -B pinedra-gpu/driver/tools/render_capture.py "$capture" --png "$capture/result.png"
