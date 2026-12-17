#!/bin/bash
set -eu
cd "$(dirname "$0")/.."
root=$PWD
mkdir -p build/capture build/rtl-5032
capture=$(mktemp -d "$root/build/capture/video.XXXXXX")
echo "$capture"
docker run --rm --platform linux/arm/v7 --network none \
   -v "$root/build/video:/video:ro" -v "$root/.tools/pinedra-sdk-0.5.81/lib:/sdk:ro" \
   -v "$capture:/capture" debian:bullseye-slim sh -ec '
   LD_LIBRARY_PATH=/sdk /video/video-test --check
   /video/capture /capture'
python3 -B pinedra-gpu/driver/tools/render_capture.py "$capture" --png "$capture/result.png"
docker run --rm --network none --entrypoint /bin/sh \
   -v "$root/pinedra-gpu:/gpu:ro" -v "$root/build/rtl-5032:/obj" -v "$capture:/capture" \
   -w /gpu/sim/core_ring verilator/verilator:v5.032 -ec '
   make OPT_FAST=-O0 OBJ=/obj VERILATOR="verilator -j 6" /obj/Vtb_core_ring
   cd /capture
   cp /gpu/rtl/setup/setup_ucode.hex .
   /obj/Vtb_core_ring +timeout=60000000 +stuck=5000000 > rtl.log
   cat rtl.log
   grep -qx PASS rtl.log'
(cd "$capture" && python3 -B "$root/pinedra-gpu/sim/core_ring/check.py" bins.pickle)
python3 -B port/check-frame.py "$capture"
