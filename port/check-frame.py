"""Regression checks independent of comparing RTL against driver packets."""
from pathlib import Path
import re
import sys

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "pinedra-gpu/model"))
from pinedra.image import read_png_rgb

capture = Path(sys.argv[1])
rows = read_png_rgb(capture / "result.png")
if len(rows) != 480 or any(len(row) != 640 for row in rows):
    sys.exit("Wrong resolution")
# Samples from the inspected second frame of Scene.cpp. The hollow marker
# must expose the terrain. The HUD cursor should advance one interval.
samples = {
    (410, 167): (255, 244, 178),
    (100, 340): (56, 36, 100),
    (413, 290): (93, 255, 231),
    (413, 296): (52, 81, 129),
    (100, 430): (15, 13, 44),
    (66, 430): (102, 255, 235),
}
for (x, y), expected in samples.items():
    if rows[y][x] != expected:
        sys.exit(f"Unexpected pixel at {x},{y}: {rows[y][x]} versus {expected}")
log = (capture / "rtl.log").read_text()
if "153600 framebuffer words compared, 0 differ" not in log or "overflow 0" not in log:
    sys.exit("Incomplete framebuffer comparison or GPU overflow")
cycles = int(re.search(r"(\d+) cycles from the epoch to the fence", log)[1])
elapsed = cycles / 100_000  # default 100 MHz core_ring simulation
print(f"640x480 GPU-only simulation at 100 MHz: {elapsed:.3f} ms of {1000/60:.3f} ms")
if elapsed > 1000/60:
    sys.exit("Synthetic frame exceeded the GPU budget")
