#!/usr/bin/env python3
"""ABOUT's pictures (src/about.h): the maker's mark from docs/img/mark.png, a dot a byte, and the QR code of the manual's address.
Run it again if either changes (pip install segno Pillow). """
from pathlib import Path
import segno
from PIL import Image

R = Path(__file__).resolve().parent.parent
URL = "https://rastapopolix.github.io/achuma/manual/"
q = segno.make(URL, error="l", micro=False, boost_error=False)
rows = [int("".join(str(int(c)) for c in r), 2) for r in q.matrix]
# the mark's colours, as an ink and a strength of screen.c: 0 the ground, 1-4 green (30, 45, 75 %, whole), 5 yellow, 6 pink, 7 white
C = {(0, 0, 0): 0, (0x14, 0x39, 0x1d): 1, (0x2b, 0x73, 0x39): 2, (0x48, 0xbf, 0x60): 3, (0x60, 0xff, 0x80): 4, (0xff, 0xd0, 0x20): 5, (0xff, 0x58, 0xb0): 6, (0xf0, 0xf0, 0xf0): 7}
im = Image.open(R / "docs/img/mark.png").convert("RGB")
assert im.size == (120, 120)
v = [C[im.getpixel((x, y))] for y in range(120) for x in range(120)]
# the rings: how many lines of the ground, two dots apart, lie between a dot and the ox (tools/mark-rings.png); 31: none, the figure or the soil
g = Image.open(R / "tools/mark-rings.png")
b = [v[y * 120 + x] | g.getpixel((x, y)) << 3 for y in range(120) for x in range(120)]
o = ["/* made by tools/about.py: a QR code of " + URL + " , a row each, its left module the highest bit; and the maker's mark, 120 x 120: a dot's ink, and its ring << 3 */",
     f"enum {{ QR_N = {len(rows)} }};", "static const u32 QR[QR_N] = {" + ", ".join(f"0x{r:08X}u" for r in rows) + "};", "static const u8 MARK[14400] = {"]
o += ["    " + ",".join(map(str, b[i:i + 60])) + "," for i in range(0, len(b), 60)] + ["};"]
(R / "src/about.h").write_text("\n".join(o) + "\n")
print(URL, len(rows))
