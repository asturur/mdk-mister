"""Check Kurt and the muzzle flash against Pinedra's reference renderer."""
import os
from pathlib import Path
import subprocess
import sys

root = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(root / "pinedra-gpu/model"))
from pinedra.image import read_png_rgb


def capture(bilinear, mipmaps):
    env = dict(os.environ, MDK_HDMI_MODE="800x600", MDK_CAPTURE_BILINEAR=str(bilinear),
               MDK_CAPTURE_MIPMAPS=str(mipmaps))
    run = subprocess.run(["bash", "port/capture-game.sh", "--level=3", "--fps=60",
                          "--walk=5", "--fire", "--wait=4"], cwd=root, env=env,
                         stdout=subprocess.PIPE, text=True)
    print(run.stdout, flush=True)
    run.check_returncode()
    return read_png_rgb(Path(run.stdout.splitlines()[0]) / "result.png")


def check(base, frame):
    # Opaque interiors should be invariant. Transparent holes show the world,
    # so comparing the entire sprite rectangle would reject correct images.
    for label, x, y, w, h in [("Kurt", 386, 352, 29, 71), ("flash", 430, 287, 22, 22)]:
        if any(a[x:x+w] != b[x:x+w] for a, b in zip(base[y:y+h], frame[y:y+h])):
            sys.exit(f"Filtering changed the {label} sprite")
    if all(base[y][350:390] == frame[y][350:390] for y in range(200, 240)):
        sys.exit("Filtering did not change the scenery")


if __name__ == "__main__":
    base = capture(False, False)
    # With repeating NPOT uploads even nearest sampling darkened these two
    # transparent edge pixels to (3,3,3) and (15,15,12) over the brown floor.
    if base[295][422] != (115, 99, 49) or base[284][453] != (165, 140, 90):
        sys.exit("Unexpected background at the muzzle flash edge")
    for flags in [(True, False), (False, True), (True, True)]:
        check(base, capture(*flags))
    print("Kurt and muzzle flash passed all four filter combinations")
