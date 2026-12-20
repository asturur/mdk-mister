"""Reproduce the scope rounding issue in Pinedra without MDK or a board.

Run with PYTHONPATH=pinedra-gpu/model python3 scripts/check-scissor.py
"""
from pinedra.interp import pixel_attributes, sample_depths
from pinedra.setup import SAMPLE_OFFSETS_1X, setup_triangle
from pinedra.state import SCISSOR_MAX, SCISSOR_MIN, StateSnapshot


def vertex(x, y, z, s, t):
    return dict(x=x << 8, y=y << 8, z=z, rhw=1.0, s=[s], t=[t],
                r=255, g=255, b=255, a=255, fog=0)


triangle = [vertex(0, 0, 10000000, 0, 0),
            vertex(905, 0, 13001234, 1, 0),
            vertex(0, 720, 11012345, 0, 1)]


def sample(left, top, right, bottom):
    # Native Pinedra coordinates, with Y increasing down the screen.
    regs = [0] * 256
    regs[SCISSOR_MIN] = (top << 16) | left
    regs[SCISSOR_MAX] = (bottom << 16) | right
    state = StateSnapshot(regs, (), None)
    rec = setup_triangle(triangle, state, 1280, 720, 0, (True, False))
    x, y = 703, 40
    assert left <= x < right and top <= y < bottom
    assert (x + 0.5) / 905 + (y + 0.5) / 720 < 1
    _, _, tex = pixel_attributes(rec, x, y)
    s, _ = tex[0]
    depth, = sample_depths(rec, x, y, SAMPLE_OFFSETS_1X)
    # Nearest filtering of a 256-wide texture at mip level zero.
    return s, (s * 256) >> 16, depth


if __name__ == "__main__":
    print("scissor (L,T,R,B)       S16.16  texel X  depth24")
    for box in [(0, 0, 1280, 720), (400, 0, 1280, 720), (0, 0, 800, 600)]:
        s, u, z = sample(*box)
        print(f"{str(box):<23} {s:6}  {u:7}  {z:7}")
