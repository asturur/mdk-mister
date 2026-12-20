# MiSTer development notes

The Level 3 capture comes from an ARM run using the local GOG data. The Verilator replay matched all 153,600 framebuffer words and 6,402 tile references against the model. This checks the GPU packet stream. It does not compare the picture with the desktop renderer.

### Mission transitions

The [ARM transition test](port/test-transition.sh) runs as part of `bash port/test-game.sh`.
It triggers mission 1's ending with `--level=7 --event=1`, advances the stream and
score screens, saves before mission 2, completes freefall and loads LEVEL6. It
then saves in the level and verifies two quick loads against the snapshot hash.
The test uses temporary saves, Easy difficulty and a 256 MiB Docker limit.

The camera and script callbacks used to keep each other alive, and the game
held the previous viewer while loading its replacement. In ARM emulation,
five quick loads of LEVEL7 in one process peaked at about 440 MiB RSS before
the fix and 166 MiB after. In a separate run with a 220 MiB container limit
the original process exited with status 137 during LEVEL6 loading. The patched
process reached gameplay. These limits reproduce memory pressure in emulation.
The cause of the reported crash on the player's board remains unconfirmed.

### Board measurements

The [sniper scope measurements](results/sniper-scope.md) compare uncapped
rendering at all seven resolutions and isolate the cost of each bullet camera.
The [scissor reproducer](scripts/check-scissor.py) shows why the renderer
preserves the top-left corner of the main view.

The [Video menu tests](results/video-modes.txt) cycled through all seven HDMI resolutions and switched from 4:3 to 16:9 while paused. After resuming, the final 90 intervals averaged 59.97 swaps/s. The menu at 720 × 540 and the 1280 × 720 walk both averaged 29.99 swaps/s with the 30 fps cap. The CRT profile kept a 640 × 480 buffer and retained the saved 960 × 540 HDMI choice when changing the cap. The launcher clears both PND_HZ and PND_VSYNC because either can override the swap interval requested by SDL.

For widescreen at 60 Hz, 960 × 540 averaged 59.98 swaps/s in both the walk and the scope. At 1280 × 720 the scope averaged 39.67 swaps/s, with 25.01 ms of GPU work per frame. The 960 × 720 scope averaged 47.99 swaps/s. These short tests use the stock Pinedra core and measure game swaps, with no external HDMI or CRT timing measurement.

The [800 × 600 HDMI run](results/hdmi-800x600.txt) used VSync, audio, MSAA off and the stock 125 MHz Pinedra core. Each opening used `--walk=5 --fire --fps=60 --wait=5`. The table samples the final 240 swap intervals, excluding initial loading. The menu, sniper scope and retained-background room ran for five seconds each. Freefall ran for nine seconds. The GPU averaged 14.87 ms in the scope, leaving less headroom than in the other samples. All ten captured BMPs measured 800 × 600. These results measure the game's framebuffer and pacing, independently of the final HDMI scaler settings.

On the replacement MiSTer, five-second walk-and-fire samples in internal levels 3, 7 and 8 averaged 59.97 swaps/s each over their last 240 intervals. Freefall averaged 59.76 with a 38.34 ms transition. The HDMI and CRT scripts both launched the game and returned to the menu on normal exit. The tests captured the render buffer, leaving the analog field timing unverified on this board.

The old menu loaded all eight slideshow GIFs as the 82-frame opening animation ended. The MiSTer patch decodes one image per update during the five-second idle delay. With `--menu --fps=60`, swap 168 went from 107.66 ms to 16.71 ms. The five- and nine-second BMPs each matched their respective baseline byte for byte. A separate 42 ms interval around swap 82 remains. These comparisons used HDMI timing, audio and VSync at 640 × 480.

The first hardware pass used 640 × 480, VSync and audio, before the panorama and mirror passes were added. Level 7 walk averaged 60.06 swaps/s over 720 gameplay intervals after the first eight loading and startup intervals. Its slowest gameplay interval was 18.72 ms. The full process including loading averaged 44.0 swaps/s.

Five-second walk and fire tests sampled the last 240 intervals per starting area. Rates are application swaps. The number of distinct frames actually displayed may differ. These short tests say little about later arenas.

| Internal level | Swaps/s | 95th percentile in ms | Intervals over 25 ms |
| --- | ---: | ---: | ---: |
| 3 | 60.05 | 16.77 | 0 |
| 4 | 59.35 | 17.94 | 3 |
| 5 | 60.27 | 16.78 | 0 |
| 6 | 60.11 | 16.81 | 0 |
| 7 | 60.09 | 16.80 | 1 |
| 8 | 51.71 | 25.75 | 14 |

After moving the mixer to 48 kHz, skipping inaudible samples and streaming menu images as BGRA, Level 8 averaged 60.05 swaps/s with one interval over 25 ms in the same window. The animated menu rose from 30.84 to 55.47 swaps/s over the last 121 frames. A 192 ms menu stall was observed.

### Visual checks on MiSTer

At 800 × 600, internal level 3 produced distinct frames for all four combinations of Bilinear and Mipmaps. The sampled 2× health and inventory digits stayed identical. Switching mipmaps on from pause with bilinear already enabled gave the same image as starting with both enabled outside the item message rectangle. Pinedra builds missing mip levels on upload. The FPGA selects the nearest level and samples one texel or blends four within that level. The HUD, menus and streams stay at level zero with nearest sampling.

With a 60 fps cap, both filters together and both off measured 59.97 swaps/s after the first 60 swaps. These short HDMI tests used `--fps=60` and a 2× HUD. The level 3 walk (`--walk=5 --fire --wait=4`, 188 intervals) used a peak texture heap of 20.1 MB with both enabled and 15.4 MB with both off. The level 7 scope (`--sniper --wait=3`, 128 intervals) used 18.1 MB and 14.8 MB respectively. These samples exclude initial loading and texture generation stalls.

For the HUD check, capture the same 800 × 600 frame with `hud_scale=1` and `hud_scale=2` using `--level=3 --give=SW_GATT,SW_HBOMB,SW_HBOMB,SW_DUMMY,SW_KEY,SW_TWIST --fps=60 --wait=1.5`. Pinedra resampled repeating textures with non-power-of-two dimensions even with nearest filtering. Clamping overlay textures to the edge let the SDK pad them instead. All 4,784 sampled pixels in opaque parts of the health and inventory readouts matched a 2× replication of the 1× capture. I also checked the zoom number at full zoom at 640 × 360 and 960 × 540.

The [depth test](port/main.cpp) draws an inclined decal, its wall and an object in the other arena at seven distances and eight camera depths each. A 320 × 240 centre sample showed [172,800 incorrect pixels](results/depth-before.txt) out of 4,300,800. Adding 32 D24 units of polygon offset per decal layer reduced this to [zero](results/depth-after.txt). The same test retained all 76,800 sampled pixels across a swap with no scene draws. This covers a controlled case. Very distant layers near other geometry still merit inspection.

The [board results](results/visual-checks.txt) include three stages. The first sampled all six openings with the sky enabled, each around 60 swaps/s. The second includes the decal offset and isolated the moving track in freefall. The last preloaded the static terrain, reducing the interval at the transition from 128.85 ms to 37.25 ms. The 60 intervals around that transition averaged 59.07 swaps/s. The later dive averaged 60.05. These are brief samples, with no monitor capture or full playthrough.

Set `MISTER_HOST` and `MISTER_SSH_SOCKET` as described in the [README](README.md#testing). The [hardware capture script](port/test-visual.sh) accepts internal level numbers 3–8 and named scenes. Run with the standalone Pinedra SDK core idle, the installed libraries and game data, and an open MiSTer SSH control socket. The temporary executable, saves and captures live in RAM on the board. The script prints a local output directory. The [checker](port/check-visual.py) uses Pillow and NumPy.

```sh
bash port/build.sh
bash port/test-depth.sh
bash port/test-visual.sh 7 3 8 4 5 6
bash port/test-visual.sh intro fire keep exit fall dive stream menu sniper rounds
python3 port/check-visual.py build/board/visual.XXXXXX
```

Each scene captures ten consecutive simulation frames at 800 × 600 by default. Set `MDK_HDMI_MODE=640x480` to repeat the earlier checks. Blocking readback slows playback. Timing uses the preceding 60 swap intervals where available. Spikes are single-frame channel changes of at least 48 levels that return within 8 levels. The checker reports the most affected 16 × 16 tile for review. Motion, gunfire and scripted flashes can also trigger it. Framebuffer captures cannot detect scanout or CRT field faults.

### Implementation and limits

- [Build targets](port/game.cmake) share MDK game code between the card executable and a local ARM runner. The [SDL2 window](port/Window.Pinedra.cpp) handles keyboard, mouse, one mapped controller and GL presentation. The audio mixer queues stereo floats to SDL2. Physical controller mapping, sound quality and long play sessions need testing.
- [Renderer](port/Renderer.Pinedra.cpp) preserves mesh and texture lifetimes, palette swaps, animated frames, depth bands, transparency, the canvas and scoped insets. The first draw uses the starting arena until the scripts take over. Rooms requesting the previous frame copy the last presented surface on the GPU. Sky angles are interpolated on a 20 × 15 grid. Mirrors use vertex angles and row shifts. Both are approximations. Freefall uses a single haze pass and a screen-wide blend for whitening, so its fade can differ slightly from the palette effect. Enhanced rendering, stereo and replacement texture mods are unavailable.
- The [capture runner](port/capture-game.sh) uses MDK's screenshot trigger to save the exact frame's command ring and memory, then renders a PNG locally. The on-device executable instead reads the framebuffer after swapping for a requested BMP. The card reserves F12 for MiSTer's menu.
- GOG supplied all six levels. The separate upstream FLC test expects pie.flc and shiny.flc, absent from this installer. Game data, capture memory and images stay local.

### Rebuild and test

Follow the [setup instructions](README.md#build) once. Run these commands from this directory.

```sh
bash port/package-game.sh
bash port/test-game.sh
TOUR=1 bash port/test-game.sh
bash port/capture-game.sh --level=3 --wait=2 --walk=2
# Use the capture directory printed by the previous command.
bash port/check-game-rtl.sh build/capture/game.XXXXXX
python3 port/timings.py build/board/mdk-first
```

With the matching core loaded and idle, a direct test on the board is `cd /media/fat/mdk && MDK_BENCH=1 ./hdmi.sh --level=8 --walk=4 --fire --wait=5 --screenshot=/tmp/check.bmp`. It writes a fresh frame log to `/tmp/mdk-hdmi.csv`, temporary test saves and settings to `/tmp/mdk-bench`, and the driver log to `/tmp/mdk-hdmi.log`. Normal runs use `/media/fat/mdk/user`.

## Earlier synthetic video test

**Target 16.67 ms per frame.** The initial MiSTer video test runs an original synthetic scene using the new [Pinedra backend](port/Renderer.Pinedra.cpp) for MDK's Renderer API. It does not contain game data or run the game loop. [Setup and controls](port/CARD.txt) cover installation, the startup script change, removal and logs.

| Shortcut | Output and pacing |
| --- | --- |
| MDK Video HDMI | Full 640 × 480 render resolution, VSync on. Requests 60 Hz on compatible HDMI displays. The scaler determines the physical output resolution. |
| MDK Video CRT | Full 640 × 480 buffer, native 525-line timing. In the Video OSD select 15 kHz, Interlaced, 60 Hz, VSync follows Analog video. This profile retains its own OSD settings. One update per field gives about 60 motion samples and 30 complete field pairs per second. |

### Results and limits

- Frame simulation used MDK vertex and matrix types, indexed textures, perspective, depth bands, CPU mesh streaming and blended HUD batches. The renderer submitted 2,560 triangles in six draws before clipping. The second frame had zero new texture uploads. All 153,600 framebuffer words and 4,807 tile references matched Pinedra's model. The command ring took 642,226 clocks from session start to fence, or 6.42 ms in the 100 MHz bench. The bench omits CPU work, physical DDR contention and real presentation.
- Scanout simulation separately verified the 125 MHz core's 480p and 480i outputs at 59.9736 Hz, including the light flicker filter. The package uses the SDK's 125 MHz core, disables MSAA and leaves the ARM clock alone. It records swap intervals over 600 frames after 120 warmup frames. Those intervals measure application pacing. This simulation measures scanout independently of gameplay.
- The [MDK header](https://github.com/asturur/mdk-sdl/blob/367cc6fcddf34de3195a0ece71a010deb06820fd/src/engine/render/Renderer.h) selects the backend with MDK_PINEDRA. Pinedra's checkout remains unmodified. The test links the SDK's SDL2 and GL. The sample sky is a textured plane.

### Build the video test

After [setup](README.md#build), run the video tests with the following commands.

```sh
bash port/package.sh
bash port/test-package.sh
bash port/test-frame.sh
bash port/test-scan.sh
```

The package check loads both entry points with immediate symbol binding in an ARMv7 container. The frame check uses an emulated device, the Python model and Verilator 5.032. The scanout check verifies field timing, pixel values and underruns.

## Upstream revisions

| Source | Revision | Useful starting point |
| --- | --- | --- |
| [mdk-sdl](https://github.com/asturur/mdk-sdl/tree/367cc6fcddf34de3195a0ece71a010deb06820fd/) | `367cc6fcddf34de3195a0ece71a010deb06820fd` | [Engine architecture](https://github.com/asturur/mdk-sdl/blob/367cc6fcddf34de3195a0ece71a010deb06820fd/docs/architecture.md), [renderer interface](https://github.com/asturur/mdk-sdl/blob/367cc6fcddf34de3195a0ece71a010deb06820fd/src/engine/render/Renderer.h) |
| [pinedra-gpu](https://github.com/catallo/pinedra-gpu/tree/10e9016c9f4733a7824020805cfa285644b13b1f/) | `10e9016c9f4733a7824020805cfa285644b13b1f` | [GPU budget](https://github.com/catallo/pinedra-gpu/blob/10e9016c9f4733a7824020805cfa285644b13b1f/sdk/docs/02-the-gpu.md), [SDL2 runtime](https://github.com/catallo/pinedra-gpu/blob/10e9016c9f4733a7824020805cfa285644b13b1f/sdk/docs/04-sdl2.md), [driver](https://github.com/catallo/pinedra-gpu/tree/10e9016c9f4733a7824020805cfa285644b13b1f/driver/) |

## Early headless experiments

- **ARMv7 Linux.** Zig 0.16.0 and its libc++ cross-compiled MDK's core, formats, engine, game, headless SDL3 and executable for Cortex-A9 hard float with a glibc 2.31 baseline. The executable ran `--help` in an emulated ARMv7 Bullseye container. The build omits the shader directory and desktop video drivers. It cannot display the game.
- **ARM test log.** 4 core, 52 formats and 492 game tests passed. 139 require game or beta data. The [runner](probe/run-mdk.sh) also explicitly excludes three tests because [IntroSplashTests](https://github.com/asturur/mdk-sdl/blob/367cc6fcddf34de3195a0ece71a010deb06820fd/tests/game/IntroSplashTests.cpp#L47) and [QuickSaveTests](https://github.com/asturur/mdk-sdl/blob/367cc6fcddf34de3195a0ece71a010deb06820fd/tests/game/QuickSaveTests.cpp#L49) form a reference from a null UI pointer, which traps in this debug build. The import fixtures failed on Docker's overlay filesystem and passed with tmpfs. Check directory enumeration and case-insensitive lookup on the actual card.
- **[Rendering probe](probe/palette.cpp).** The ARM build of Pinedra's C driver sent three draws and six triangles to an emulated device. The probe uses MDK's real 24-byte Vertex, Palette::FromRgb, ColourMips::Expand and DepthBands. One half uses GL_EXT_paletted_texture and the other uses CPU-expanded RGBA. A yellow rectangle in the back depth band is drawn last. It must appear only through index zero, even though its local depth is nearer.
- **FPGA simulation log.** All 8,192 pixels of the synthetic 128 × 64 frame matched the expected colors in Pinedra's Python model. The same 171 command words ran through the SystemVerilog core in Verilator 5.032. All 4,096 framebuffer words and 44 tile record references matched. The locally installed 5.050 build stalled before consuming commands. The script uses the project's [CI version](https://github.com/catallo/pinedra-gpu/blob/10e9016c9f4733a7824020805cfa285644b13b1f/.github/run_benches.sh).

These checks establish CPU portability and one rendering path. The probe bypasses the game loop, window system and real DDR interface. No original data, hardware, controller, audio output, level load time, peak memory or gameplay frame rate was tested.

## Software rendering experiment

The [CPU benchmark](port/SoftwareBench.h) redraws one real frame from each retail level after two seconds of walking. It runs in RAM with no GPU device, one CPU rendering thread and a fixed scene. The MiSTer stayed in MENU and the SDK clock utility reported 800 MHz. Each resolution gets three warmup draws and 25 timed draws. The resolutions reuse the same camera and geometry. The 600 × 360 case measures the original pixel count with the port's projection.

| Internal level | 640 × 480 median ms | 600 × 360 median ms | 320 × 240 median ms |
| --- | ---: | ---: | ---: |
| 3 | 80.63 | 60.87 | 32.50 |
| 4 | 75.08 | 55.24 | 25.55 |
| 5 | 69.54 | 52.04 | 26.07 |
| 6 | 67.72 | 49.67 | 23.52 |
| 7 | 91.13 | 67.11 | 32.68 |
| 8 | 83.05 | 63.35 | 35.30 |

Measured work includes clearing RGBA and depth, transforming and clipping vertices, scan conversion, nearest texture sampling, palette lookup, cutouts, depth bands, blending and the HUD. Perspective is approximated in spans of up to eight pixels. Sky pixels are sampled only where opaque draws left the depth buffer untouched. One tint per triangle approximates Gouraud shading. Line and mirror draws and insets are omitted. The shared startup banner still describes the GL display profile. Only lines starting with `CPU` report the offscreen benchmark.

These are rendering times, excluding simulation, building the draw list and sky grid, audio, scaling and display transfer. The Level 3 image rendered in ARM emulation matched the hardware CPU checksum and fell within ten RGB values per channel of the Pinedra reference for 95.4% of pixels.

The [1997 engine](https://github.com/asturur/mdk-sdl/blob/367cc6fcddf34de3195a0ece71a010deb06820fd/docs/original-engine.md) capped the game around 29 fps with a 600 × 360 indexed view, BSP ordering and no depth buffer. The MiSTer port uses the modern material-grouped draw queue. An original-style software implementation would require a separate visibility and drawing path. The current benchmark is separate from the playable build.

To reproduce with the local toolchain, an existing MiSTer control SSH session, an idle board and game data already installed, run `bash port/build-cpu.sh` then `bash port/time-cpu.sh`. The latter runs at low priority, removes its temporary RAM files on exit and writes the local board log. No core changes are required.

## Reproduce from this directory

Requires CMake 3.22+, Ninja, Python 3 and Docker with ARMv7 emulation. The local Zig installation is under `.tools`. On a fresh checkout install it with `python3 -m pip install --no-deps --only-binary=:all: --target .tools ziglang==0.16.0` or export ZIG as the absolute path to that compiler.

```sh
bash probe/check-mdk.sh
bash probe/run-mdk.sh
bash probe/build-palette.sh
RTL=1 bash probe/run-palette.sh
```

Omit `RTL=1` for the model alone. Each run writes a fresh directory under `build/capture` with the ring, memory image, expected framebuffer and result.png. The headless SDL3 test build undefines _TIME_BITS because the newer 64-bit time entry points are absent on glibc 2.31. The palette build adds parentheses to a NEON macro argument in a generated copy of gl_tex.c for Clang. Neither workaround changes the clones.
