#!/bin/bash
set -eu
cd "$(dirname "$0")/.."
mkdir -p build/crt
cp pinedra-gpu/sim/scanout/run.py build/crt/
docker run --rm --network none --entrypoint /bin/sh \
  -v "$PWD/pinedra-gpu:/gpu:ro" -v "$PWD/build/crt:/out" -w /gpu/sim/scanout \
  verilator/verilator:v5.032 -ec '
    make PIX=5 OBJ=/out/obj_dir5 VERILATOR="verilator -j 6" /out/obj_dir5/Vtb_scanout
    cd /out
    PIX=5 python3 run.py p480_640x480 i480_640x480 i480_mix1'
