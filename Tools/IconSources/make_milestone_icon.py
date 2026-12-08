# Makes the Road Maker milestone icon (a white glyph like the game's HUB icons) from milestone_icon_source.png, the
# design drawn by the author on a grey background: the grey becomes transparent, the white stays white.
# Run with Python 3 + Pillow + NumPy.
import os
import numpy as np
from PIL import Image

HERE = os.path.dirname(os.path.abspath(__file__))
src = np.array(Image.open(os.path.join(HERE, 'milestone_icon_source.png')).convert('RGBA')).astype(float)
lum = src[..., :3].mean(-1)
grey = np.median(lum[:, :5])  # the background, at the left edge
out = np.zeros_like(src)
out[..., :3] = 255
out[..., 3] = np.clip((lum - grey) / (255 - grey), 0, 1) * src[..., 3]
Image.fromarray(out.astype(np.uint8)).resize((512, 512), Image.LANCZOS).save(
    os.path.join(HERE, '..', 'Icons', 'T_Icon_Schematic_RoadMaker.png'))
