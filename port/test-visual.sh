#!/bin/bash
# With the standalone Pinedra core loaded and idle, capture real board frames
# into local folders. No writes to the SD card, no interference with saves.
set -euo pipefail
cd "$(dirname "$0")/.."
socket=${MISTER_SSH_SOCKET:-"$PWD/build/mister.sock"}
host=${MISTER_HOST:-mister.local}
mode=${MDK_HDMI_MODE:-800x600}
case "$mode" in 640x480|720x540|800x600|960x720|640x360|960x540|1280x720) ;; *) exit 2 ;; esac
mkdir -p build/board
out=$(mktemp -d "$PWD/build/board/visual.XXXXXX")
echo "$out"
if [ "$#" = 0 ]; then set -- 7 3 8 4 5 6; fi
for scene in "$@"; do
    case "$scene" in 3|4|5|6|7|8|menu|sniper|rounds|fall|dive|stream|keep|intro|fire|exit) ;; *) exit 2 ;; esac
    case " ${seen:-} " in *" $scene "*) echo "Duplicate scene $scene" >&2; exit 2 ;; esac
    seen="${seen:-} $scene"
done
hash=$(shasum -a 256 build/game/mdk-mister | cut -d' ' -f1)
ssh -S "$socket" -o BatchMode=yes -o ConnectTimeout=8 root@"$host" "expected=$hash; export PND_MODE=$mode; set -- $*;"'
    set -eu
    dir=$(mktemp -d /tmp/mdk-gfx.XXXXXX)
    cd "$dir"
    trap "cd /tmp && rm -rf -- \"$dir\"" EXIT
    cat > game
    echo "$expected  game" | sha256sum -c - >&2
    chmod +x game
    export LD_LIBRARY_PATH=/media/fat/mdk/lib MDK_DATA_DIR=/media/fat/mdk/game-data
    export PND_MSAA=0 PND_240P=0 PND_VSYNC=1 PND_SPLASH=0 PND_STATS=1
    scenes="$*"
    for scene in $scenes; do
        test "$(cat /tmp/CORENAME)" = "Pinedra SDK" && ! pidof mdk-mister game depth >/dev/null || { echo "Need idle standalone Pinedra" >&2; exit 1; }
        mkdir "$scene"
        export MDK_USER_DIR="$dir/user-$scene" PND_FRAMELOG="$dir/$scene/frame.csv"
        wait=2
        case "$scene" in
            menu) set -- --menu ;;
            sniper) set -- --level=7 --sniper ;;
            rounds) set -- --level=3 --at=0,120,138.2,75.5 --sniper=1,9 --fire --trace; wait=1.85 ;;
            fall) set -- --fall=7; wait=6 ;;
            dive) set -- --fall=7; wait=9 ;;
            stream) set -- --stream=7 ;;
            intro) set -- --level=7; wait=0 ;;
            keep) set -- --level=3 --at=3,1241,-931,96 --profile ;;
            fire) set -- --level=3 --walk=5 --fire; wait=4 ;;
            exit) set -- --level=7 --walk=10; wait=7 ;;
            *) set -- --level=$scene --walk=5 ;;
        esac
        echo "Capturing $scene" >&2
        timeout 55 ./game --original --stereo=off --fps=60 --wait=$wait --frames="$dir/$scene,10,1" "$@" > "$scene/game.log" 2>&1 || { tail -10 "$scene/game.log" >&2; exit 1; }
        test -s "$scene/frame009.bmp"
        grep -q "render target $PND_MODE" "$scene/game.log"
    done
    tar -czf - $scenes
' < build/game/mdk-mister | tar -xzf - -C "$out"
