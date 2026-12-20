# MDK sniper scope on MiSTer

At 640×360 with three bullet cameras, sharing sky vertices improved the
initial scope optimization by about 7 FPS with SDL audio on either CPU.
The renderer still draws every active camera on every frame. Audio
placement remains automatic in the game.

## Low-resolution follow-up

The original automatic runs mixed two different CPU placements. Pinedra
reported SDL audio on CPU 0 in all three 640×360 baseline runs and CPU 1
in all three optimized runs at the first statistics sample (swap 120).
The game thread runs on CPU 0, and the graphics driver runs on CPU 1.
Pinedra periodically moves SDL audio and timer threads to balance load.
See `place_threads` in `pinedra-gpu/driver/src/thread.c`. A snapshot
cannot establish placement for every frame.

For the follow-up, each process used `PND_AUDIO_CORE=0` or
`PND_AUDIO_CORE=1`. Both driver reports confirmed the requested CPU.
Each cell is one uncapped run of the same 29 swaps described below.
The three columns show the original renderer, scope clipping with the
smaller ammunition depth clear, and that same optimization with indexed
sky geometry. The game used 2× MSAA and audio throughout.

| Resolution | SDL CPU | Trace | Original FPS | Scope FPS | Indexed FPS |
|---|---:|---|---:|---:|---:|
| 640×360 | 0 | Off | 52.38 | 54.56 | 61.54 |
| 640×360 | 1 | Off | 40.17 | 50.52 | 57.78 |
| 640×480 | 0 | Off | 50.63 | 52.62 | 56.87 |
| 640×480 | 1 | Off | 46.64 | 48.06 | 55.34 |
| 640×360 | 0 | On | 51.95 | 51.71 | 59.39 |
| 640×360 | 1 | On | 48.67 | 50.33 | 57.84 |
| 640×480 | 0 | On | 50.98 | 51.83 | 55.58 |
| 640×480 | 1 | On | 46.59 | 48.22 | 48.98 |

With the initial scope build at 640×360, moving SDL from CPU 0 to CPU 1
cost 4.04 FPS with tracing off. That is enough to explain the earlier
2.04 FPS drop. Keeping placement fixed removed the consistent slowdown.
The 40.17 FPS run had an unusually high 31.30 ms 95th percentile and is
included in full. Untraced runs used the same frame offsets verified in
the traced runs (248 swaps, ticks 109–137). The short samples measure a
burst and do not establish a sustained frame rate.

The 20×15 sky grid previously sent 1,800 vertices per complete view.
It now sends 336 shared vertices plus copies where the panorama wraps,
and 1,800 16-bit indices. This preserves triangle order, the camera
projection and texture coordinates. At 640×360 with audio on CPU 1 and
tracing off, driver CPU time fell from 16.24 to 14.13 ms. GPU time was
11.74 and 11.80 ms respectively, with zero measured GPU wait in both.
This reduces the driver work that recurs for each active camera.

With automatic placement, the packaged build averaged **57.47 FPS at
640×360 and 60.55 FPS at 640×480** with tracing off. The frame 120 report
showed audio on CPU 1 and CPU 0 respectively. With tracing on, both runs
reported CPU 1 and measured 57.67 and 55.05 FPS. The 1280×720 check measured
59.77 FPS in the static scope, 57.35 FPS at full zoom and 37.47 FPS in
the three-camera window. GPU time still limits throughput at that size.
The clean Collection build with indexed geometry, also using automatic
placement and tracing off, measured 57.54 FPS at 640×360 and 57.98 FPS
at 640×480.

## Initial scope optimization, before indexed sky geometry

MiSTer with Pinedra 1.6.3 at 125 MHz, SDK 0.5.81, original assets,
audio on, 2× MSAA, fresh settings and `PND_VSYNC=0`. The driver override
takes precedence over the game's requested swap interval. The test used
`--original --stereo=off --fps=60` for a fixed simulation step. FPS here is
1,000 divided by the mean swap interval in milliseconds. It measures
rendering throughput independently of HDMI refresh.

| Resolution | Scope before | Scope after | Three cameras before | Three cameras after |
|---|---:|---:|---:|---:|
| 640×360 | 114.58 | 148.96 | 52.47 | 50.43 |
| 640×480 | 92.46 | 127.09 | 49.10 | 47.96 |
| 720×540 | 78.07 | 109.62 | 48.55 | 51.26 |
| 800×600 | 65.97 | 96.47 | 42.60 | 47.35 |
| 960×540 | 65.52 | 95.64 | 43.26 | 49.47 |
| 960×720 | 47.99 | 71.08 | 34.00 | 41.82 |
| 1280×720 | 39.67 | 59.86 | 29.80 | 37.23 |

The 640-wide burst results are the medians of three runs per build. Other
entries are single runs. At 640×360 the slowdown repeated across all three
runs (52.07–52.49 before, 50.38–50.46 after) even as GPU time fell from
about 14.1 to 11.7 ms. The follow-up above controls for the different
audio placements. At 640×480 the ranges overlap (46.92–49.97 and 43.78–48.31).

The scope sample used the last 240 swaps of `--level=7 --sniper --wait=5`.
At 1280×720, GPU time fell from 25.10 to 16.64 ms. The 95th percentile
swap interval was 16.80 ms after the change. At full zoom
(`--sniper=0.25`) throughput rose from 36.64 to 57.34 FPS.

The burst used `--level=3 --at=0,120,138.2,75.5 --sniper=1,9 --fire --trace --wait=4`.
We aligned the last 180 swaps with the simulation trace, counting a swap
only when all three cameras were active for that tick and the two previous
ticks to allow for queueing. We used the same 29 ticks at 1.817–2.283
seconds in every three-camera comparison, excluding later bursts that
varied between runs.
Across the entire 180 swaps, including periods with fewer cameras, the same
scene averaged 34.69 and 45.51 FPS. A separate single-shot test
(`--level=3 --at=0,120,150,75.5 --sniper=1,-30 --sniper-fire --trace --wait=4`)
rose from 44.53 to 66.67 FPS over 141 active samples. The different aim and
position matter when comparing scenes.

## Bullet camera cost before indexing

Each watching projectile requests a separate 3D view. Its small viewport
limits the pixels drawn, but the renderer still submits the sky and scene
geometry again. A diagnostic build kept the simulation and inset clears
running and limited the number of views drawn during the three-camera burst
at 1280×720. The shipping code has no such limit.

| Views drawn | Samples | FPS | GPU ms | CPU ms across threads |
|---:|---:|---:|---:|---:|
| 0 | 29 | 54.01 | 18.52 | 17.50 |
| 1 | 29 | 46.70 | 21.19 | 23.86 |
| 2 | 29 | 41.58 | 24.05 | 32.59 |
| 3 | 29 | 37.23 | 26.86 | 40.56 |

The CPU counters sum concurrent work and cannot be added to GPU time.
The three views together added about 8.3 ms of GPU work and 23.1 ms of
CPU work across threads. At low resolutions the GPU can finish well before
the next submission. Further improvements there would need to reduce the
work of replaying the scene.

## Pixel checks and the Pinedra scissor

The renderer derives the opening from the scope mask, keeps the upper-left
origin fixed, trims the right and bottom edges and skips whole sky cells
hidden above and to the left. Retained backgrounds bypass main-view clipping.
Bullet cameras retain their own viewports. The ammunition depth clear follows
the projected models during reload and falls back to the full inset if
projection is unsafe.

Tightening all four edges changed 1,931–1,946 visible RGB pixels per frame
in the burst. Pinedra SPEC §9.3.3 uses the clipped bounding box to set the
reference point for the attribute planes in §9.3.5. Moving that point can
change the rounded texture coordinates and depth. The following test uses
the reference model at Pinedra revision `10e9016` and needs no game data.

```sh
PYTHONPATH=pinedra-gpu/model python3 scripts/check-scissor.py
```

For pixel (703, 40), moving only the left edge from 0 to 400 changes the
fixed-point S coordinate from 50943 to 50944. Nearest sampling of a 256-wide
texture changes from column 198 to 199. Depth changes from 12389927 to
12389939. Moving only the right and bottom edges leaves both unchanged.

A diagnostic renderer submitted identical queued geometry twice on the board,
first without the optimization and then with it. Before indexing, all 50 frame pairs matched
in RGB across seven resolutions in total. Cases included overlapping shots,
flight, impacts, reloads, different ammunition, zoom and ordinary gameplay.
The comparison excluded retained backgrounds because presenting twice changes
the previous frame. Timing runs used normal single rendering.

With indexed geometry, 81 of 82 pairs matched in the first pass, including
all 20 low-resolution burst frames. One 1280×720 full-zoom frame differed
at 1,874 pixels in the ammunition region. The cause remains unknown.
Repeating that comparison and drawing the original twice and the indexed
version twice at 11 capture points gave 34 matching comparisons. Independent
full-zoom BMPs from both the packaged and Collection builds also matched
the original byte for byte.

The standalone and Collection patches produced identical sources against
`asturur/mdk-sdl` revision `367cc6fc`. The initial Collection build
ran on MiSTer using the same installed libraries as the standalone tests.
At 1280×720 it measured 59.78 FPS in the scope and 37.23 FPS during the
three-camera overlap. The static scope BMP matched the standalone capture
byte for byte.

For a repeatable visual smoke test, run the following with the standalone
SDK core idle and the MiSTer SSH socket configured. This separate check
uses VSync on and MSAA off and tests all three window interiors over ten
frames. The ARM game test also checks the camera slots at 1.900 seconds.

```sh
out=$(MDK_HDMI_MODE=1280x720 bash port/test-visual.sh rounds)
python3 port/check-visual.py "$out"
```
