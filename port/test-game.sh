#!/bin/bash
set -eu
cd "$(dirname "$0")/.."
out=$(mktemp -d "$PWD/build/check-game.XXXXXX")
echo "$out"
unzip -q build/mdk-mister.zip -d "$out"
cmp "$out/mdk/core/PinedraMDK.rbf" ".tools/pinedra-sdk-0.5.81/core/Pinedra SDK.rbf"
cmp "$out/mdk/mdk-mister" build/game/mdk-mister
test ! -e "$out/mdk/game-data"
docker run --rm --ulimit core=0 --platform linux/arm/v7 --network none --tmpfs /tmp \
    -e TOUR="${TOUR:-0}" -e SEED="${SEED:-1}" -v "$out:/card:ro" -v "$PWD/build/game:/test:ro" \
    -v "${MDK_DATA_DIR:-$PWD/game-data}:/data:ro" -w /tmp \
    -e LD_LIBRARY_PATH=/card/mdk/lib -e LD_BIND_NOW=1 -e MDK_DATA_DIR=/data -e MDK_USER_DIR=/tmp/user \
    debian:bullseye-slim sh -ec '
    /card/mdk/hdmi.sh --check >/dev/null
    /card/mdk/crt.sh --check >/dev/null
    scenes="menu options fall sniper keep 3 4 5 6 7 8"
    if [ "$TOUR" = 1 ]; then scenes="3 4 5 6 7 8"; fi
    for scene in $scenes; do
        case "$scene" in
            menu) set -- --menu ;;
            options) set -- --menu --options ;;
            fall) set -- --fall=7 ;;
            sniper) set -- --level=7 --sniper ;;
            keep) set -- --level=3 --at=3,1241,-931,96 --profile ;;
            *) set -- "--level=$scene" --walk=2 --fire ;;
        esac
        wait=2
        if [ "$scene" = fall ]; then wait=6; fi
        if [ "$TOUR" = 1 ]; then
            set -- "--level=$scene" --soak="$SEED" --tour
            wait=60
        fi
        echo "Testing $scene"
        export MDK_USER_DIR="/tmp/user-$scene"
        /test/mdk-capture --hidden --original --mute --wait="$wait" --screenshot=/tmp/check.bmp "$@" > /tmp/log 2>&1 || { tail /tmp/log; exit 1; }
        grep -E "Level [0-9]:|Kurt at|Soak end|Soak problem|^Kurt died|^Stream after|frame=" /tmp/log
        if [ "$scene" = keep ]; then grep -F "(Keep)" /tmp/log; fi
        if [ "$TOUR" = 1 ]; then
            # Same end conditions as the upstream soak_test.sh.
            if grep -q "^Soak problem" /tmp/log; then exit 1; fi
            grep -Eq "^Soak end .*problems 0|^Kurt died|^Stream after" /tmp/log || { tail /tmp/log; exit 1; }
        fi
        grep -q "unsupported=0 dropped=0 overflow=0" /tmp/log
        if grep -Eq "(unsupported|dropped|overflow)=[1-9]" /tmp/log; then exit 1; fi
    done'
