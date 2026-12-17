#!/bin/bash
# Run after port/build.sh with the standalone Pinedra core loaded and idle.
set -euo pipefail
cd "$(dirname "$0")/.."
socket=${MISTER_SSH_SOCKET:-"$PWD/build/mister.sock"}
host=${MISTER_HOST:-mister.local}
hash=$(shasum -a 256 build/video/video-test | cut -d' ' -f1)
ssh -S "$socket" -o BatchMode=yes -o ConnectTimeout=8 root@"$host" "expected=$hash;"'
    set -eu
    test "$(cat /tmp/CORENAME)" = "Pinedra SDK" && ! pidof mdk-mister game >/dev/null || { echo "Need idle standalone Pinedra" >&2; exit 1; }
    dir=$(mktemp -d /tmp/mdk-depth.XXXXXX)
    cd "$dir"
    trap "cd /tmp && rm -rf -- \"$dir\"" EXIT
    cat > depth
    echo "$expected  depth" | sha256sum -c -
    chmod +x depth
    export LD_LIBRARY_PATH=/media/fat/mdk/lib
    export PND_MODE=640x480 PND_MSAA=0 PND_240P=0 PND_VSYNC=1 PND_SPLASH=0
    timeout 30 ./depth --check-depth
' < build/video/video-test
