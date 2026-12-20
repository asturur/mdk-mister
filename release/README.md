# MDK for Pinedra Collection

MDK **0.1.0** merged in [Collection PR #102](https://github.com/pinedra-collection/collection/pull/102).
[PR #107](https://github.com/pinedra-collection/collection/pull/107) switched Collection 0.42.0
to plain Git and the upstream MDK SDL repository. The game description still
credits Andrea Bogazzi and links to the MiSTer fork.
The [contribution](pinedra-collection.patch) is a consolidated Git diff against
[pinedra-collection/collection at dfb70e5](https://github.com/pinedra-collection/collection/tree/dfb70e501289f6ad147c528a38f97f7a67e88361).
It follows the [contribution guide](https://github.com/pinedra-collection/collection/blob/main/CONTRIBUTING.md).
Keep this backup repository separate from the Collection pull request.

## Source and packaging

The standalone build and this backup's Collection recipe use
[asturur/mdk-sdl](https://github.com/asturur/mdk-sdl), a fork of
[nautilusbits/mdk-sdl](https://github.com/nautilusbits/mdk-sdl).
Both repositories contain the pinned commit `367cc6fcddf34de3195a0ece71a010deb06820fd`.
The fork tags it as `mdk-mister-base-367cc6fc`.
[Collection PR #119](https://github.com/pinedra-collection/collection/pull/119)
and this backup clone only the fork's clean `main` branch over public HTTPS.
Collection applies eight MiSTer patches to a temporary export of the pinned commit.

The backup includes [the source snapshot](../upstream/README.md), standalone
port and this complete Collection change. No engine tree, SDK, executable, game
files, music or artwork goes into the Collection repository. Its installer
identifies the player's GOG setup or installed folders. It sources the picture
and WAV previews locally. The shared launcher runs `p_MDK|mdk|run`. No separate
MDK daemon, MGL pair, core or private driver is in the title package.

## Reproduce

From the backup repository root, use a fresh destination for the clone.

```bash
bash scripts/check-collection.sh
gh repo clone pinedra-collection/collection build/collection-review
git -C build/collection-review switch -c codex/mdk dfb70e501289f6ad147c528a38f97f7a67e88361
git -C build/collection-review apply --index --whitespace=nowarn "$PWD/release/pinedra-collection.patch"
cd build/collection-review
git diff --cached --check
git diff --cached --name-only | bash tools/ci_plan.sh
PND_NO_COLLECTION=1 JOBS=6 bash build.sh ../collection-work mdk
(cd ../collection-work && tar czf mdk-mister.tar.gz mdk-mister)
```

The example uses GitHub CLI to obtain Collection. The build itself uses
Docker, Git, curl and GNU sha256sum. The top-level
script checks the developer bundle against runtime.lock. The port verifies the
Linux Zig 0.16.0 wheel for amd64 or arm64, then builds offline in pinedra-arm.
The package is a **title artifact**, not a full Collection update. Config,
launcher and installer changes must also ship for discovery and installation.

To refresh this backup after committing changes to the Collection branch, run from
the backup root

```bash
git -C build/collection-main diff --full-index --binary dfb70e501289f6ad147c528a38f97f7a67e88361 HEAD > release/pinedra-collection.patch
bash scripts/check-collection.sh
```

The checker compares the patched engine files and the Pinedra sources against
the standalone port. Run it again whenever the port or the patches change.
The port's copies of the game sources are GPLv3. New Collection integration
files follow the repository's MPL 2.0 licensing.

## Local verification

The MDK 0.1.1 recipe matches the title directory in
[PR #119 at d70e2c3](https://github.com/pinedra-collection/collection/tree/d70e2c35a114a0526916d383080cee934cf67e85/ports/mdk).
The [scope measurements](../results/sniper-scope.md) cover the standalone
and Collection executables, including three simultaneous bullet cameras.

[Collection commit 92eba96](https://github.com/asturur/collection/commit/92eba96a2ee1336e861b52b788cbff90da0d2c99)
uses only MiSTer player one through Pinedra SDL2. The ARM input test opens two
virtual pads, checks all twelve mapped buttons and verifies that player two
cannot pause MDK. The menu test saves B, L2, R2, L3 and R3 assignments and
checks that Start still pauses. Physical button testing with a mapped USB
DualShock 4 is pending.

- Replaying the patch against the pinned base reproduced the tree at
  Collection commit `7722457` (`e944ef273d27798de28625d40215599ff91c2cc7`).
- A fresh build with runtime 0.5.82 used a local Git mirror of the public
  fork with GitHub CLI absent from PATH and credential prompts disabled.
  The ARM executable matched the one tested on MiSTer byte for byte.
- Both MiSTer builds exclude the desktop HD generator and HTTP clients.
  The Collection build and standalone package tests scan the executable for
  libcurl, the upscaler and download commands. The offline ARM capture runner
  opened the menu and all six missions with the player's installed files.
- All 13 Linux host tests passed, including GOG language selection, a mixed-case installation,
  a missing file in mission six, a CRLF settings round trip and the missing
  resolution key cases for both insertion and launcher fallback.
- On the standalone Pinedra SDK core 1.6.3 at 125 MHz with driver 0.5.81,
  the Collection binary switched from Off to 2× MSAA in Video. Launching with
  `PND_MSAA=0` disabled the row and preserved the saved preference. The
  standalone build retained 2× after relaunch and switched off while paused.
  At 960 × 720, the last 120 frames of the stationary LEVEL3 opening averaged
  59.97 fps in both runs. Mean GPU time was 13.67 ms off and 13.87 ms on.
  These temporary binaries ran directly on the SDK core. Testing the full
  Collection launch path remains outstanding.
- Config's install hint names `setup_mdk_1.0_hotfix_(56405).exe`.
  The installed game and the older file list from `setup_mdk_2.1.0.29.exe`
  both produced complete 71-file plans of 157,264,699 bytes. The real installer
  was only listed. No installation was run against the original data.
- The art test decoded the player's GIF. The ARM music tool indexed six WAV ranges.
  Audio playback has not been verified through Collection.
- Built the title through the top-level recipe with runtime 0.5.81 and cross-linked
  Config's ARM executable. The ARMv7 container started the title with eager symbol
  binding and checked missing data. A launcher probe verified the default menu,
  saved settings, overrides and unsupported-size fallback.
- Collection's game-data and size checks passed. Gitleaks v8.18.4 found no secrets
  in the local Collection history. See PR #102 for the current CI results.

## Remaining hardware checks

1. Repeat hardware testing on a MiSTer. The board reported Collection 20261217d,
   driver 0.5.81 and Pinedra core 1.6.3. The temporary executable's checksum passed.
   SSH then disconnected and the board returned at MENU with reset uptime.
   The cause is unknown. No rendered frame was confirmed for this artifact.
2. On a test installation with the new Config and launcher, check installation
   from the GOG setup, the catalogue picture, music, controller, normal exit and
   relaunch. Check New Game at level 6, HDMI mode changes, the 30/60 cap,
   settings persistence and 640 × 480 interlaced CRT output. Earlier standalone
   tests cover a different package.
