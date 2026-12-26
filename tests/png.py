"""build/*.raw to build/screens-night.png and -day.png"""
import sys, glob
import numpy as np
from PIL import Image
O = sys.argv[1]
NIGHT = [(0,0,0),(96,255,128),(255,208,32),(136,192,255),(255,88,176),(240,240,240)]
DAY = [(236,232,220),(16,84,34),(100,60,8),(30,50,140),(140,16,46),(34,34,34)]
F = {'night': [1,.75,.6,.45,.3], 'day': [1,.85,.65,.5,.35]}
fs = sorted(glob.glob(O + '/*.raw')); W = 7; H = (len(fs) + W - 1) // W
for name, P in (('night', NIGHT), ('day', DAY)):
    lut = np.zeros((256, 3), np.uint8); o = Image.new('RGB', (W * 250, H * 250), '#555')
    for v in range(40):
        if (v & 7) < 6: lut[v] = [round(b + (c - b) * F[name][v >> 3]) for c, b in zip(P[v & 7], P[0])]
    for i, f in enumerate(fs): o.paste(Image.fromarray(lut[np.fromfile(f, np.uint8).reshape(120, 120)]).resize((240, 240), 0), (i % W * 250 + 5, i // W * 250 + 5))
    o.save(f'{O}/screens-{name}.png')
