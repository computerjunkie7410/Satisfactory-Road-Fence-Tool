# Draws the Road Maker milestone icon (a white glyph like the game's HUB icons): a straight road seen from above,
# dashed centre line cut out, a kerb bar on each side. Run with Python 3 + Pillow.
import os
from PIL import Image, ImageDraw

S = 2048   # drawn large, scaled down for smooth edges
OUT = 512


def box(x0, y0, x1, y1):
    return [x0 * S, y0 * S, x1 * S, y1 * S]


img = Image.new('RGBA', (S, S), (255, 255, 255, 0))
draw = ImageDraw.Draw(img)
WHITE = (255, 255, 255, 255)
CLEAR = (255, 255, 255, 0)
# kerbs
draw.rectangle(box(0.04, 0.0, 0.13, 1.0), fill=WHITE)
draw.rectangle(box(0.87, 0.0, 0.96, 1.0), fill=WHITE)
# road
draw.rectangle(box(0.21, 0.0, 0.79, 1.0), fill=WHITE)
# dashed centre line: a short dash at the top, a full one in the middle, one running off the bottom
for y0, y1 in ((0.0, 0.14), (0.36, 0.64), (0.86, 1.0)):
    draw.rectangle(box(0.465, y0, 0.535, y1), fill=CLEAR)
img = img.resize((OUT, OUT), Image.LANCZOS)
img.save(os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', 'Icons', 'T_Icon_Schematic_RoadMaker.png'))
