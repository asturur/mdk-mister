#!/bin/bash
set -eu
cd "$(dirname "$0")/.."
# These upstream test fixtures construct a Ui& from a null pointer. Debug
# builds trap before their assertions. Keep null checks on for all other cases.
exclude=IntroSplashTests.ShortSplashIsSkipped,QuickSaveTests.NameCorrectionsEraseInOrder,QuickSaveTests.NamePromptAsksForKeyboard
docker run --rm --network none --tmpfs /tmp --platform linux/arm/v7 \
    -v "$PWD/build/armhf:/tests:ro" -w /tmp buildpack-deps:bullseye-curl \
    sh -ec '/tests/mdk-sdl --help > /dev/null && /tests/mdk_core_tests && /tests/mdk_formats_tests && /tests/mdk_game_tests "$1"' \
    sh "--test-case-exclude=$exclude"
