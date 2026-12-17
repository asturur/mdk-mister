#!/bin/bash
set -eu
cd "$(dirname "$0")/.."
mkdir -p build/capture
capture=$(mktemp -d "$PWD/build/capture/test.XXXXXX")
docker run --rm --network none --platform linux/arm/v7 \
    -v "$PWD/build/probe:/tests:ro" -v "$capture:/capture" debian:bullseye-slim \
    /tests/palette-probe /capture
python3 -B pinedra-gpu/driver/tools/render_capture.py "$capture" --png "$capture/result.png"
python3 -B probe/check-pixels.py "$capture/result.png"
if [ "${RTL:-0}" = 1 ]; then
    root=$PWD
    mkdir -p build/rtl-5032
    docker run --rm --network none --entrypoint /bin/sh \
        -v "$root/pinedra-gpu:/gpu:ro" -v "$root/build/rtl-5032:/obj" -v "$capture:/capture" \
        -w /gpu/sim/core_ring "${SIM_IMAGE:-verilator/verilator:v5.032}" -ec '
        make OPT_FAST=-O0 OBJ=/obj VERILATOR="verilator -j 6" /obj/Vtb_core_ring
        cd /capture
        cp /gpu/rtl/setup/setup_ucode.hex .
        /obj/Vtb_core_ring +timeout=3000000 +stuck=200000 > rtl.log
        cat rtl.log
        grep -qx PASS rtl.log'
    (cd "$capture" && python3 -B "$root/pinedra-gpu/sim/core_ring/check.py" bins.pickle)
fi
