"""build/*.raw (a screen, then its colours) to build/screens.png"""
import sys, glob
import numpy as np
from PIL import Image
O = sys.argv[1]
fs = sorted(glob.glob(O + '/*.raw')); W = 7; H = (len(fs) + W - 1) // W; o = Image.new('RGB', (W * 250, H * 250), '#555')
for i, f in enumerate(fs):
    b = np.fromfile(f, np.uint8); o.paste(Image.fromarray(b[14400:].reshape(128, 3)[b[:14400].reshape(120, 120)]).resize((240, 240), 0), (i % W * 250 + 5, i // W * 250 + 5))
o.save(f'{O}/screens.png')
