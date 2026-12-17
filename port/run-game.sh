#!/bin/sh
set -eu
cd "$(dirname "$0")"
export LD_LIBRARY_PATH="$PWD/lib"
export MDK_DATA_DIR="$PWD/game-data" MDK_USER_DIR="$PWD/user"
export PND_MODE=640x480 PND_MSAA=0 PND_240P=0 PND_VSYNC=1 PND_SPLASH=0
unset PND_SCAN_HZ PND_VRR PND_HZ
case "${0##*/}" in
    hdmi.sh) mode=hdmi; export PND_HZ=60 ;;
    crt.sh) mode=crt ;;
    *) exit 2 ;;
esac
if [ "${1:-}" = --check ]; then
    echo "$mode $PND_MODE vsync=$PND_VSYNC 240p=$PND_240P HDMI-Hz=${PND_HZ:-native}"
    LD_BIND_NOW=1 exec ./mdk-mister --help
fi
if [ ! -f "$MDK_DATA_DIR/TRAVERSE/TRAVSPRT.BNI" ]; then
    echo "Missing MDK data at $MDK_DATA_DIR" >&2
    exit 1
fi
mkdir -p "$MDK_USER_DIR"
if [ "${MDK_BENCH:-0}" = 1 ]; then
    export PND_FRAMELOG="/tmp/mdk-$mode.csv" PND_STATS=120
    : > "$PND_FRAMELOG"
    export MDK_USER_DIR=/tmp/mdk-bench
fi
if [ "$#" -eq 0 ]; then set -- --menu; fi
exec ./mdk-mister --original --stereo=off "$@" > "/tmp/mdk-$mode.log" 2>&1
