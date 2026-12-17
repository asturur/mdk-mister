# MDK on MiSTer FPGA

A playable development port of [MDK SDL](https://github.com/nautilusbits/mdk-sdl) for the MiSTer DE10-Nano. The ARM processor runs the game and sends draw calls to [Pinedra](https://github.com/catallo/pinedra-gpu). The target is 640 × 480 at 60 fps, with a separate 480i CRT profile. The prebuilt Pinedra core runs at 125 MHz. Building the game requires no Quartus installation.

You need your own MDK game files. This repository contains the port, build scripts and tests. The installer, retail data, SDK binaries and captured game images stay local.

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

If Zig 0.16.0 is already installed, set `ZIG` to its absolute path and skip the pip command. Setup clones both [pinned revisions](scripts/versions.sh), applies the [MDK patch](patches/mdk-sdl.patch) and verifies the Pinedra SDK 0.5.81 archive against its SHA-256 digest. The output is `build/mdk-mister.zip`.

## Play

1. Extract the zip to the root of your MiSTer SD card.
2. Copy your original `TRAVERSE`, `MISC`, `STREAM` and `FALL3D` folders into `/media/fat/mdk/game-data/`.
3. Once per boot, run **Scripts → MDK_Launcher**. Select **Other → MDK HDMI** or **Other → MDK CRT**.

For 480i on a compatible CRT, select **Analog video → 15 kHz**, **15 kHz lines → Interlaced**, **15 kHz refresh → 60 Hz** and **VSync follows → Analog video** in the core's Video OSD. This gives about 60 fields per second. The CRT shortcut keeps separate settings. See [installation and controls](port/GAME.txt).

## Status

All six level openings ran at about 60 swaps per second in short board samples. One 37 ms interval remained at the transition into freefall. A [hardware test](results/depth-after.txt) for overlapping walls and decals passed at seven distances. Testing continues for z-fighting, flashing and missing textures later in the game. The sky and mirrors use approximate projections. The software renderer is an experimental benchmark.

[Development notes](NOTES.md) cover measurements, limitations and the [visual checks](results/visual-checks.txt).

## Testing

For ARM tests, install Docker with ARMv7 emulation and put the four retail folders under `game-data/` or set `MDK_DATA_DIR` to their parent directory.

```sh
bash port/test-game.sh
bash port/capture-game.sh --level=3 --walk=2 --wait=2
```

The [hardware checks](NOTES.md#visual-checks-on-mister) require the standalone Pinedra core loaded and idle, the installed game data and libraries, and an existing SSH control connection. The scripts default to `MISTER_HOST=mister.local` and `MISTER_SSH_SOCKET=$PWD/build/mister.sock`. Override these for your board. The visual checker uses NumPy and Pillow.

## Working on the port

The [renderer](port/Renderer.Pinedra.cpp), [SDL2 platform layer](port/Window.Pinedra.cpp) and [ARM build](port/game.cmake) are tracked directly. The upstream checkouts are separate Git repositories. To include edits made under `mdk-sdl/src/`, run `bash scripts/export-mdk.sh` and review `git diff -- patches/mdk-sdl.patch` before committing. The export includes new source files and leaves the upstream staging area untouched.

## Credits and licensing

MDK SDL is by Marek Draškaba and contributors. The port follows MDK SDL's [GNU GPL version 3](LICENSE). Pinedra and its SDK retain their upstream licenses. The original game and its assets belong to their respective rights holders.
