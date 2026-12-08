# Draws the Road Maker milestone icon (a white glyph like the game's HUB icons): an S-curved road going into the
# distance, seen in perspective, with its edge lines and dashed centre line cut out. Run with Python 3 + Pillow.
import os
import math
from PIL import Image, ImageDraw

S = 2048   # drawn large, scaled down for smooth edges
OUT = 512
N = 400


def at(v):
    """v: 0 at the bottom (near), 1 at the far end. Screen-space centre x, y and half width (0..1 units)."""
    persp = 1.0 / (1.0 + 4.0 * v)             # shrinks into the distance
    y = 1.0 - (1.0 - persp) / (1.0 - 1.0 / 5.0)  # 1 at the bottom, 0 at the far end
    x = 0.5 + 0.30 * math.sin(v * 1.6 * math.pi + 0.35) * (0.35 + 0.65 * persp) - 0.05
    return x, y, 0.46 * persp


def side(off, v0=0.0, v1=1.0, n=N):
    pts = []
    for i in range(n + 1):
        v = v0 + (v1 - v0) * i / n
        x, y, w = at(v)
        pts.append((x + off * w, y))
    return pts


def band(o0, o1, v0=0.0, v1=1.0, n=N):
    return side(o0, v0, v1, n) + side(o1, v0, v1, n)[::-1]


road = band(-1.0, 1.0)
LW = 0.06
holes = [band(-0.86, -0.86 + LW), band(0.86 - LW, 0.86)]
# dashes along the middle, shorter in the distance
k = 0
while True:
    v0 = k * 0.075
    if v0 >= 0.97:
        break
    persp = 1.0 / (1.0 + 4.0 * v0)
    holes.append(band(-LW / 2, LW / 2, v0 + 0.012, min(v0 + 0.012 + 0.04 * (0.4 + persp), 0.99), 12))
    k += 1

xs = [p[0] for p in road]
ys = [p[1] for p in road]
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
    draw.polygon(T(pl), fill=(255, 255, 255, 0))
img = img.resize((OUT, OUT), Image.LANCZOS)
img.save(os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', 'Icons', 'T_Icon_Schematic_RoadMaker.png'))
