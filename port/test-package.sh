#!/bin/bash
set -eu
cd "$(dirname "$0")/.."
out=$(mktemp -d "$PWD/build/check.XXXXXX")
unzip -q build/mdk-video.zip -d "$out"
cmp "$out/mdk-video/core/MDK Video.rbf" ".tools/pinedra-sdk-0.5.81/core/Pinedra SDK.rbf"
docker run --rm --platform linux/arm/v7 --network none \
   -v "$out:/card:ro" -w /card/mdk-video debian:bullseye-slim sh -ec '
    export LD_BIND_NOW=1
    ./hdmi.sh --check
    ./crt.sh --check'
