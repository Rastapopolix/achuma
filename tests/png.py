"""build/*.raw to build/screens.png, night above day"""
import sys, glob
import numpy as np
from PIL import Image
O = sys.argv[1]
NIGHT = [(0,0,0),(96,255,128),(255,208,32),(136,192,255),(255,88,176),(240,240,240)]
DAY = [(236,232,220),(16,84,34),(100,60,8),(30,50,140),(140,16,46),(34,34,34)]
F = [1,.75,.6,.45,.3]
fs = sorted(glob.glob(O + '/*.raw')); o = Image.new('RGB', (len(fs)*250, 500), '#555')
for j, P in enumerate((NIGHT, DAY)):
    lut = np.zeros((256,3), np.uint8)
    for v in range(40):
        if (v & 7) < 6: lut[v] = [round(b + (c-b)*F[v>>3]) for c, b in zip(P[v&7], P[0])]
    for i, f in enumerate(fs): o.paste(Image.fromarray(lut[np.fromfile(f, np.uint8).reshape(120,120)]).resize((240,240), 0), (i*250+5, j*250+5))
o.save(O + '/screens.png')
