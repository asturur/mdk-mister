#!/bin/bash
# Uses an existing SSH connection from the MiSTer control helper.
# Stay off the display, use the installed SDL2 and game data read-only.
set -euo pipefail
cd "$(dirname "$0")/.."
socket=${MISTER_SSH_SOCKET:-"$PWD/build/mister.sock"}
host=${MISTER_HOST:-mister.local}
mkdir -p build/cpu
hash=$(shasum -a 256 build/game/mdk-cpu-bench | cut -d' ' -f1)
ssh -S "$socket" -o BatchMode=yes -o ConnectTimeout=8 root@"$host" "expected=$hash;"'
    set -eu
    test "$(cat /tmp/CORENAME)" = MENU || { echo "Board is busy"; exit 1; }
    dir=$(mktemp -d /tmp/mdk-cpu.XXXXXX)
    cd "$dir"
    trap "cd /tmp && rm -rf -- \"$dir\"" EXIT
    cat > bench
    echo "$expected  bench" | sha256sum -c -
    chmod +x bench
    export LD_LIBRARY_PATH=/media/fat/mdk/lib
    export MDK_DATA_DIR=/media/fat/mdk/game-data MDK_USER_DIR="$dir/user"
    for level in 3 7 8 4 5 6; do
        test "$(cat /tmp/CORENAME)" = MENU || { echo "Board in use"; exit 1; }
        echo "Test level $level"
        timeout 40 nice -n 10 ./bench --level=$level --original --hidden --mute --walk=2 --wait=2 --screenshot="$dir/frame.bmp"
    done
' < build/game/mdk-cpu-bench | tee build/cpu/board.log
