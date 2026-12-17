#!/bin/sh
set -eu
cd "$(dirname "$0")"
export LD_LIBRARY_PATH="$PWD/lib"
export PND_MODE=640x480 PND_MSAA=0 PND_240P=0 PND_VSYNC=1 PND_SPLASH=0
export PND_HUD=1 PND_STATS=1
unset PND_SCAN_HZ PND_VRR PND_HZ
case "${0##*/}" in
    hdmi.sh) mode=hdmi; export PND_HZ=60 ;;
    crt.sh)  mode=crt ;; # OSD selects 15 kHz, interlaced, 60 Hz and analog sync
    *) exit 2 ;;
esac
export PND_FRAMELOG="/tmp/mdk-video-$mode.csv"
if [ "${1:-}" = --check ]; then
    echo "$mode $PND_MODE vsync=$PND_VSYNC 240p=$PND_240P HDMI-Hz=${PND_HZ:-native}"
    exec ./video-test --check
fi
exec ./video-test > "/tmp/mdk-video-$mode.log" 2>&1
