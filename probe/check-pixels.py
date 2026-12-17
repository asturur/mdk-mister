"""Check both halves independently, including orientation and coverage."""
from pathlib import Path
import sys

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "pinedra-gpu/model"))
from pinedra.image import read_png_rgb

rows = read_png_rgb(sys.argv[1])
if len(rows) != 64 or any(len(row) != 128 for row in rows):
    sys.exit("Unexpected frame dimensions")
expected = [(255, 255, 0), (255, 0, 0), (0, 255, 0), (0, 0, 255)]
for y, row in enumerate(rows):
    for x, pixel in enumerate(row):
        want = expected[(y // 32) * 2 + (x % 64) // 32]
        if pixel != want:
            sys.exit(f"Pixel ({x}, {y}) was {pixel}, expected {want}")
print("All 8192 pixels match, including palette index zero and both depth bands.")
