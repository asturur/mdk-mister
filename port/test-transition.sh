#!/bin/bash
# Run the first two missions in one process. A separate launch hides leaked levels.
set -euo pipefail
cd "$(dirname "$0")/.."
log=$(mktemp "$PWD/build/transition.XXXXXX")
echo "Testing mission 1 to 2, log in $log"
trap 'tail -25 "$log" >&2' ERR

# Skip the stream and debriefing. Held fire advances the score rows.
presses=Menu.Back@9,Menu.Back@11,Menu.Back@11.3,Menu.Back@11.6
# Accept the default save name, advance the briefing, then land, save and reload twice.
presses+=,Menu.Accept@18,Menu.Accept@18.5,Menu.Back@19,Menu.Accept@20
presses+=,QuickSave@61,Menu.Accept@61.5,QuickLoad@62,QuickLoad@63

# Leave room for ARM emulation, but not for a retained copy of every loaded mission.
docker run --rm --ulimit core=0 --platform linux/arm/v7 --network none --tmpfs /tmp \
    --memory=256m --memory-swap=256m -v "$PWD/build/game:/test:ro" \
    -v "$PWD/.tools/pinedra-sdk-0.5.81/lib:/sdk:ro" -v "${MDK_DATA_DIR:-$PWD/game-data}:/data:ro" \
    -w /tmp -e LD_LIBRARY_PATH=/sdk -e MDK_DATA_DIR=/data -e MDK_USER_DIR=/tmp/user \
    -e SDL_AUDIODRIVER=dummy -e PND_MODE=800x600 debian:bullseye-slim sh -ec '
    mkdir -p "$MDK_USER_DIR"
    echo difficulty=Easy > "$MDK_USER_DIR/settings.cfg"
    exec timeout 120 /test/mdk-capture --hidden --original --level=7 --fire --event=1 \
        --fps=60 --wait=65 --screenshot=/tmp/check.bmp --press="$1"' sh "$presses" > "$log" 2>&1

grep -F 'Stream ended after LEVEL7: Survived' "$log"
grep -E '^Score-O-matic: [1-9]' "$log"
grep -F 'Statistics: Briefing' "$log"
grep -F 'Fall ended' "$log"
test "$(grep -cx 'Saved game 2: level 6' "$log")" -eq 2
test "$(grep -c '^Level 6: .* arenas' "$log")" -eq 3
snapshot=$(grep '^snapshot hash ' "$log")
test "$(grep -Fxc "restored ${snapshot#snapshot }" "$log")" -eq 2
grep -qx 'Saved /tmp/check.bmp' "$log"
if grep -E '(unsupported|dropped|overflow)=[1-9]' "$log"; then exit 1; fi
