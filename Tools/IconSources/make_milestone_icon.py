# Draws the Road Maker milestone icon (a white glyph like the game's HUB icons): a winding road going into the
# distance, wide at the bottom and tapering to a point, with its dashed centre line cut out. Run with Python 3 + Pillow.
import os
import math
from PIL import Image, ImageDraw

S = 2048   # drawn large, scaled down for smooth edges
OUT = 512
N = 600

# The road's middle line in screen space (0..1, y down), from the near end (bottom) to the far end.
KEYS = [(0.86, 1.04), (0.50, 0.86), (0.30, 0.68), (0.42, 0.50), (0.64, 0.38), (0.62, 0.25), (0.40, 0.17), (0.22, 0.15)]


def catmull(p0, p1, p2, p3, t):
    t2, t3 = t * t, t * t * t
    return tuple(0.5 * (2 * p1[i] + (-p0[i] + p2[i]) * t + (2 * p0[i] - 5 * p1[i] + 4 * p2[i] - p3[i]) * t2
                        + (-p0[i] + 3 * p1[i] - 3 * p2[i] + p3[i]) * t3) for i in range(2))


def middle():
    pts = []
    keys = [KEYS[0]] + KEYS + [KEYS[-1]]
    segs = len(KEYS) - 1
    for s in range(segs):
        for i in range(N // segs):
            pts.append(catmull(keys[s], keys[s + 1], keys[s + 2], keys[s + 3], i / (N // segs)))
    pts.append(KEYS[-1])
    return pts


MID = middle()
# distance along the line, for the width and the dashes
LEN = [0.0]
for a, b in zip(MID, MID[1:]):
    LEN.append(LEN[-1] + math.dist(a, b))
TOTAL = LEN[-1]


def half_width(s):
    t = s / TOTAL
    return 0.17 * (1.0 - t) ** 1.25 + 0.004


def normal(i):
    a = MID[max(i - 1, 0)]
    b = MID[min(i + 1, len(MID) - 1)]
    dx, dy = b[0] - a[0], b[1] - a[1]
    n = math.hypot(dx, dy) or 1.0
    return (-dy / n, dx / n)


def band(o0, o1, s0=0.0, s1=None):
    s1 = TOTAL if s1 is None else s1
    left, right = [], []
    for i, p in enumerate(MID):
        if LEN[i] < s0 or LEN[i] > s1:
            continue
        nx, ny = normal(i)
        w = half_width(LEN[i])
        left.append((p[0] + nx * w * o0, p[1] + ny * w * o0))
        right.append((p[0] + nx * w * o1, p[1] + ny * w * o1))
    return left + right[::-1]


road = band(-1.0, 1.0)
# dashes along the middle, their length and gaps shrinking with the road's width
holes = []
s = 0.02
while s < TOTAL * 0.9:
    w = half_width(s)
    length = 0.55 * w
    holes.append(band(-0.11, 0.11, s, s + length))
    s += length + 0.45 * w

pts = road
xs = [p[0] for p in pts]
ys = [p[1] for p in pts]
minx, maxx, miny, maxy = min(xs), max(xs), min(ys), max(ys)
sc = S / max(maxx - minx, maxy - miny)
ox = (S - (maxx - minx) * sc) / 2
oy = (S - (maxy - miny) * sc) / 2


def T(pl):
    return [((x - minx) * sc + ox, (y - miny) * sc + oy) for x, y in pl]


img = Image.new('RGBA', (S, S), (255, 255, 255, 0))
draw = ImageDraw.Draw(img)
draw.polygon(T(road), fill=(255, 255, 255, 255))
for pl in holes:
    if len(pl) >= 3:
        draw.polygon(T(pl), fill=(255, 255, 255, 0))
img = img.resize((OUT, OUT), Image.LANCZOS)
img.save(os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', 'Icons', 'T_Icon_Schematic_RoadMaker.png'))
