#!/bin/bash
set -eu
cd "$(dirname "$0")/.."
root=$PWD
capture=$(cd "${1:?supply a capture-game.sh output directory}" && pwd)
test -s "$capture/result.png"
mkdir -p build/rtl-5032
docker run --rm --network none --entrypoint /bin/sh \
   -v "$root/pinedra-gpu:/gpu:ro" -v "$root/build/rtl-5032:/obj" -v "$capture:/capture" \
   -w /gpu/sim/core_ring verilator/verilator:v5.032 -ec '
   make OPT_FAST=-O0 OBJ=/obj VERILATOR="verilator -j 6" /obj/Vtb_core_ring
   cd /capture
   cp /gpu/rtl/setup/setup_ucode.hex .
   /obj/Vtb_core_ring +timeout=60000000 +stuck=5000000 > rtl.log
   tail -10 rtl.log
   grep -qx PASS rtl.log'
(cd "$capture" && python3 -B "$root/pinedra-gpu/sim/core_ring/check.py" bins.pickle)
