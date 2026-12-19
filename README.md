# MDK on MiSTer FPGA

A playable development port of [MDK SDL](https://github.com/asturur/mdk-sdl) for the MiSTer DE10-Nano. The ARM processor runs the game and sends draw calls to [Pinedra](https://github.com/catallo/pinedra-gpu). HDMI targets 800 × 600 at 60 fps. The CRT profile keeps 640 × 480 for 480i. The prebuilt Pinedra core runs at 125 MHz. Building the game requires no Quartus installation.

You need your own MDK game files. This repository contains the port, build scripts and tests. The installer, retail data, SDK binaries and captured game images stay local.

## Release preparation

The [Collection contribution](release/README.md) includes the pinned source recipe,
launcher, installer and tests. The [source backup](upstream/README.md) can recreate
the patched MDK engine if the official checkout becomes unavailable. Run
`bash scripts/check-collection.sh` to compare the two sets of engine sources offline.

## Build

Use a macOS or Linux machine with Bash, Git, GitHub CLI, CMake 3.22+, Ninja, Python 3, pip, shasum, tar, zip and unzip. The tested cross-compiler is Zig 0.16.0.

```sh
gh auth status
gh repo clone asturur/mdk-mister
cd mdk-mister
bash scripts/setup.sh
python3 -m pip install --no-deps --only-binary=:all: --target .tools ziglang==0.16.0
bash port/package-game.sh
```

If Zig 0.16.0 is already installed, set `ZIG` to its absolute path and skip the pip command. Setup fetches MDK SDL from our [public fork](https://github.com/asturur/mdk-sdl) at the commit tagged `mdk-mister-base-367cc6fc`. It clones both [pinned revisions](scripts/versions.sh), applies the [MDK patch](patches/mdk-sdl.patch) and verifies the Pinedra SDK 0.5.81 archive against its SHA-256 digest. The output is `build/mdk-mister.zip`.

## Play

1. Extract the zip to the root of your MiSTer SD card.
2. Copy your original `TRAVERSE`, `MISC`, `STREAM` and `FALL3D` folders into `/media/fat/mdk/game-data/`.
3. The only menu entries are **Other → MDK HDMI** and **Other → MDK CRT**. These MGLs load the FPGA core and select its display profile. The ARM game needs a separate start command.

For an external integration such as Zaparoo, the on-demand commands are `/media/fat/mdk/start-game.sh hdmi` and `/media/fat/mdk/start-game.sh crt`. Each uses the matching MGL if already active or loads it first. The package installs no Scripts entries, boot hooks or background watcher. Without an ARM start command, selecting an MGL alone can leave a black screen.

Open **Options → Video** from the main menu or while paused. Use Left, Right or Accept to change a setting. MDK saves these choices in `mdk/user/settings.cfg`. The default is 800 × 600 at 60 fps with a 1× HUD.

**MSAA** smooths polygon edges. Switch it on or off from Video while playing.
It defaults to 2× on the bundled core and keeps your saved `antialiasing` choice.
Older settings files may already have it set to Off. If the launcher disables
multisampling with `PND_MSAA=0`, Video shows **Off (driver)** until the next
launch with multisampling available.

**Bilinear** smooths the 3D textures by blending adjacent texels. **Mipmaps** reduces shimmer on distant surfaces by choosing a smaller texture level. Both switches default to Off and work independently on HDMI and CRT. Enabling both uses bilinear filtering within the nearest mip level. Kurt, his muzzle flash, the HUD, menus and streamed video keep nearest-neighbour sampling.

**HUD scale** uses 1× or 2× on both HDMI and CRT. Each original HUD pixel occupies one pixel or a 2 × 2 block in the game framebuffer, before MiSTer's final scaling. At 2× on a 640-pixel-wide frame the fifth inventory item moves up a row to clear the health panel. Long messages can use the small font. Both messages and the scope's zoom number can fall back to 1× to fit. The scope mask, aiming point and camera windows stay aligned with the view. Messages and the freefall skull fade in place of fractional zoom animations.

| HDMI aspect | Render resolutions |
|---|---|
| 4:3 | 640 × 480, 720 × 540, 800 × 600, 960 × 720 |
| 16:9 | 640 × 360, 960 × 540, 1280 × 720 |

Widescreen shows more of the level to either side. MiSTer's scaler controls the final HDMI signal. For 1080p output, 720 × 540 and 960 × 540 both scale exactly 2×. For 720p, try 960 × 720 or 1280 × 720. For a one-time startup override, use e.g. `MDK_HDMI_MODE=960x540 /media/fat/mdk/start-game.sh hdmi`. This override also works with `port/capture-game.sh` and `port/test-visual.sh`.

The **30 or 60 fps cap** applies to both profiles. At 60 Hz the game waits two refreshes per frame for 30 fps or one for 60. Use a 60 Hz output and **VSync follows → HDMI** for HDMI play. Other refresh rates change the pacing proportionally. Demanding scenes can run below the cap.

For 480i on a compatible CRT, select **Analog video → 15 kHz**, **15 kHz lines → Interlaced**, **15 kHz refresh → 60 Hz** and **VSync follows → Analog video** in the core's Video OSD. This gives about 60 fields per second. The CRT shortcut keeps separate settings. See [installation and controls](port/GAME.txt).

## Controllers

Start (DualShock 4 Options) pauses. A and B accept and go back in menus. All
four face buttons can be assigned in **Options → Gamepad**, including the one
used to go back. Start or Esc cancels a gamepad assignment. The names A/B/X/Y
follow the MiSTer mapping, so Cross can appear as B. LT and RT correspond to
digital L2 and R2 presses.

MDK uses MiSTer player 1 through Pinedra SDL2. Press a button on your preferred
pad first. If a control is missing, open the MiSTer OSD (F12) while MDK runs,
choose **Define joystick buttons** and assign all twelve buttons, including
L2, R2, L3 and R3 after Start. Check both HDMI and CRT profiles if you use
both. Then choose the game actions in **Options → Gamepad**.

## Status

All six openings averaged 59.97 swaps per second in short [800 × 600 board tests](results/hdmi-800x600.txt). Menu and freefall samples included isolated 42 ms and 34 ms intervals. A [640 × 480 hardware test](results/depth-after.txt) for overlapping walls and decals passed at seven distances. Testing continues for z-fighting, flashing and missing textures later in the game. The sky and mirrors use approximate projections. The software renderer is an experimental benchmark.

[Development notes](NOTES.md) cover measurements, limitations and the [visual checks](results/visual-checks.txt).

## Testing

For ARM tests, install Docker with ARMv7 emulation and put the four retail folders under `game-data/` or set `MDK_DATA_DIR` to their parent directory.

```sh
bash port/test-game.sh
bash port/capture-game.sh --level=3 --walk=2 --wait=2
python3 -B port/test-sprites.py
```

The [hardware checks](NOTES.md#visual-checks-on-mister) require the standalone Pinedra core loaded and idle, the installed game data and libraries, and an existing SSH control connection. The scripts default to `MISTER_HOST=mister.local` and `MISTER_SSH_SOCKET=$PWD/build/mister.sock`. Override these for your board. The visual checker uses NumPy and Pillow.

## Working on the port

The [renderer](port/Renderer.Pinedra.cpp), [SDL2 platform layer](port/Window.Pinedra.cpp) and [ARM build](port/game.cmake) are tracked directly. The two upstream checkouts have their own Git repositories. This repo stores MDK SDL edits in [patches/mdk-sdl.patch](patches/mdk-sdl.patch). A fresh checkout uses `scripts/setup.sh` to apply it to the [pinned MDK revision](scripts/versions.sh).

After editing MDK SDL, run these commands from the port root.

```sh
bash scripts/export-mdk.sh
git diff -- patches/mdk-sdl.patch
bash scripts/export-mdk.sh --check
```

Commit the reviewed patch alongside the port changes. Export includes new, changed and deleted files under `src/`, `cmake/` and `third_party/`, plus `assets/icon.png` and `LICENSE`. It leaves the upstream staging area untouched. Packaging runs the same check automatically and stops if the local build inputs differ from the pinned source plus patch. You can still iterate with `bash port/build-game.sh` before exporting.

## Credits and licensing

MDK SDL is by Marek Draškaba and contributors. The port follows MDK SDL's [GNU GPL version 3](LICENSE). Pinedra and its SDK retain their upstream licenses. The original game and its assets belong to their respective rights holders.
