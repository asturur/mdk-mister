# MDK for Pinedra Collection

This is a local release candidate for **0.1.0**. The version is provisional.
The [contribution](pinedra-collection.patch) is one Git mail patch against
[pinedra-collection/collection at d8a1f0b](https://github.com/pinedra-collection/collection/tree/d8a1f0b02c242c69385dc9977aae5687927f2e98).
It follows the [contribution guide](https://github.com/pinedra-collection/collection/blob/main/CONTRIBUTING.md).
Keep this backup repository separate from the Collection pull request.

## Source and packaging

The recipe fetches [MDK SDL](https://github.com/nautilusbits/mdk-sdl) at
`367cc6fcddf34de3195a0ece71a010deb06820fd` and applies eight patches, including
the MiSTer renderer and window layer. The catalogue, notices, title description
and port README credit [asturur/mdk-mister](https://github.com/asturur/mdk-mister).
That repository is private at preparation time. The recipe works without access
to it. Resolve the public development link before submitting.

The private backup includes [the source snapshot](../upstream/README.md), standalone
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
git -C build/collection-review switch -c codex/mdk d8a1f0b02c242c69385dc9977aae5687927f2e98
git -C build/collection-review am --whitespace=nowarn "$PWD/release/pinedra-collection.patch"
cd build/collection-review
git diff HEAD^ HEAD --check
git diff --name-only HEAD^ HEAD | bash tools/ci_plan.sh
PND_NO_COLLECTION=1 JOBS=6 bash build.sh ../collection-work mdk
(cd ../collection-work && tar czf mdk-mister.tar.gz mdk-mister)
```

The build uses Docker, GitHub CLI, Git, curl and GNU sha256sum. The top-level
script checks the developer bundle against runtime.lock. The port verifies the
Linux Zig 0.16.0 wheel for amd64 or arm64, then builds offline in pinedra-arm.
The package is a **title artifact**, not a full Collection update. Config,
launcher and installer changes must also ship for discovery and installation.

To refresh this backup after editing the single Collection commit, run from
the backup root

```bash
git -C build/collection format-patch -1 --stdout --full-index --no-signature > release/pinedra-collection.patch
bash scripts/check-collection.sh
```

The checker compares the patched engine files and both Pinedra sources against
the standalone port. Run it again whenever the port or the patches change.
The port's copies of the game sources are GPLv3. New Collection integration
files follow the repository's MPL 2.0 licensing.

## Local verification

- Clean replay produced Collection tree `aca7e7e0dbcd98175618172e96b5fd6b5eaaeaf7`.
  Restoring the backup twice with cached dependencies succeeded and exporting
  the MDK patch reproduced it byte for byte.
- All 12 Linux host tests passed, including a synthetic mixed-case installation,
  a missing file in mission six and a CRLF settings round trip.
- The actual installed game and the file list from `setup_mdk_2.1.0.29.exe`
  both produced complete 71-file plans of 157,264,699 bytes. The real installer
  was only listed. No installation was run against the original data.
- The art test decoded the player's GIF. The ARM music tool indexed six WAV ranges.
  Audio playback has not been verified through Collection.
- Built the title through the top-level recipe with runtime 0.5.81 and cross-linked
  Config's ARM executable. The ARMv7 container started the title with eager symbol
  binding and checked missing data. A launcher probe verified the default menu,
  saved settings, overrides and unsupported-size fallback.
- Collection's game-data and size checks passed. Gitleaks v8.18.4 found no secrets
  in the local Collection history. The upstream CI has not run on this branch.

## Before submitting and merging

1. Confirm the public port link and version. Submit only the Collection branch
   to `main` through a draft PR. The release installer process guard changes
   `release/install.sh`, so CI plans the full ARM matrix. Maintainer approval is
   needed for shared files under the current folder rules.
2. Repeat hardware testing on a MiSTer. The board reported Collection 20261217d,
   driver 0.5.81 and Pinedra core 1.6.3. The temporary executable's checksum passed.
   SSH then disconnected and the board returned at MENU with reset uptime.
   The cause is unknown. No rendered frame was confirmed for this artifact.
3. On a test installation with the new Config and launcher, check installation
   from the GOG setup, the catalogue picture, music, controller, normal exit and
   relaunch. Check New Game at level 6, HDMI mode changes, the 30/60 cap,
   settings persistence and 640 × 480 interlaced CRT output. Record actual
   results in the PR before merge. Earlier standalone tests cover a different package.
