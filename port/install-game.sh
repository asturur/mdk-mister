#!/bin/bash
# With an existing SSH master, copy only the contents of the game package.
# The separate owner-supplied game data must already be on the card.
set -eu
cd "$(dirname "$0")/.."
socket=${MISTER_SSH_SOCKET:-"$PWD/build/mister.sock"}
host=${MISTER_HOST:-mister.local}
peer=root@$host
sshcmd=(ssh -S "$socket" -o BatchMode=yes -o ConnectTimeout=8 "$peer")
"${sshcmd[@]}" 'set -e
    test -f /media/fat/mdk/game-data/TRAVERSE/TRAVSPRT.BNI
    if pidof mdk-mister >/dev/null; then echo "Exit MDK first"; exit 1; fi
    cat /tmp/CORENAME; echo'
out=$(mktemp -d "$PWD/build/deploy.XXXXXX")
unzip -q build/mdk-mister.zip -d "$out"
# Only install the game and its Pinedra Collection launch entries.
cmp "$out/mdk/mdk-mister" build/game/mdk-mister
cmp "$out/mdk/core/PinedraMDK.rbf" ".tools/pinedra-sdk-0.5.81/core/Pinedra SDK.rbf"
(cd "$out" && find mdk "_Pinedra Collection" pinedra/cores.d -type f -print0 | xargs -0 shasum -a 256) > "$out/manifest"
# Leave unrelated files and user saves intact. Never delete destinations.
export RSYNC_RSH="ssh -S '$socket' -o BatchMode=yes -o ConnectTimeout=8"
rsync -rt --checksum "$out/mdk/" "$peer:/media/fat/mdk/"
rsync -rtR --checksum "$out/./_Pinedra Collection/" "$out/./pinedra/cores.d/mdk.txt" "$peer:/media/fat/"
"${sshcmd[@]}" 'set -e
    cd /media/fat
    sha256sum -c -
    ./mdk/hdmi.sh --check >/dev/null
    ./mdk/crt.sh --check >/dev/null' < "$out/manifest"
