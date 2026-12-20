#!/usr/bin/env python3
"""Screen test-visual.sh sequences for flicker candidates. Requires Pillow and NumPy."""
import csv
import sys
from pathlib import Path

import numpy as np
from PIL import Image


def check(scene):
    images = []
    for i in range(10):
        path = scene / f"frame{i:03}.bmp"
        with Image.open(path) as im:
            if im.size not in {(640, 480), (720, 540), (800, 600), (960, 720),
                               (640, 360), (960, 540), (1280, 720)}:
                raise ValueError(f"{path} has size {im.size}")
            images.append(np.asarray(im.convert("RGB"), dtype=np.int16))
    frames = np.stack(images)
    if np.any(frames.max(axis=(1, 2, 3)) == frames.min(axis=(1, 2, 3))):
        raise ValueError(f"{scene} has a blank frame")

    if scene.name == "rounds":
        # All three cameras watch the burst during this capture. Sample the
        # interior so the artwork around an empty window cannot pass the test.
        height, width = frames.shape[1:3]
        scale = height / 480
        for x, y in ((162, 105), (318, 95), (474, 105)):
            cx, cy = round(width / 2 + (x - 320) * scale), round(y * scale)
            dx, dy = round(45 * scale), round(20 * scale)
            for i, crop in enumerate(frames[:, cy-dy:cy+dy, cx-dx:cx+dx]):
                if len(np.unique(crop.reshape(-1, 3), axis=0)) < 32:
                    raise ValueError(f"{scene} frame {i} has an empty bullet camera at {cx},{cy}")

    # A bright or dark single-frame excursion that then returns to the
    # previous colour. Motion and scripted effects can also produce these.
    before, mid, after = frames[:-2], frames[1:-1], frames[2:]
    spike = np.any((np.abs(before - after) <= 8) &
                   (np.abs(mid - before) >= 48) & (np.abs(mid - after) >= 48), axis=3)
    # Keep partial tiles at the bottom of 360-, 540- and 600-line frames.
    height, width = frames.shape[1:3]
    padded = np.pad(spike, ((0, 0), (0, -height % 16), (0, 0)))
    tiles = padded.reshape(8, -1, 16, width // 16, 16).sum(axis=(2, 4))
    i, y, x = np.unravel_index(tiles.argmax(), tiles.shape)
    change = np.abs(np.diff(frames.mean(axis=(1, 2, 3))))
    with (scene / "frame.csv").open() as f:
        # Last ten swaps include blocking capture. Ignore those and startup.
        times = [float(row["ms"]) for row in csv.DictReader(f)][-70:-10]
    timing = "     n/a     n/a  --"
    if len(times) == 60:
        timing = f"{np.median(times):5.2f} ms  {1000 / np.mean(times):6.2f}  {sum(t > 25 for t in times):2}"
    print(f"{scene.name:7} {width}x{height} {timing}  {change.max():5.2f}  "
          f"{100 * spike.mean(axis=(1, 2)).max():6.2f}%  "
          f"{tiles.max():3}/256  frame{i+1:03} x={16*x:3} y={16*y:3}")


if __name__ == "__main__":
    if len(sys.argv) < 2:
        sys.exit("Usage: check-visual.py build/board/visual.XXXXXX [...]")
    for root in map(Path, sys.argv[1:]):
        scenes = sorted(p for p in root.iterdir() if p.is_dir())
        if not scenes:
            sys.exit(f"No sequences in {root}")
        print(root.name, "  60 intervals before capture, then 10 captured frames")
        print("scene   size      median  swaps/s  >25  ΔRGB   spikes   peak tile and location")
        for scene in scenes:
            check(scene)
