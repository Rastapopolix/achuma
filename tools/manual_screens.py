#!/usr/bin/env python3
"""docs/img/m-*.png: the manual's screens, as the firmware draws them (tools/manual_screens.mjs), night and day. Run by make manual."""
import subprocess, sys, tempfile
from pathlib import Path
from PIL import Image
R = Path(__file__).resolve().parent.parent
with tempfile.TemporaryDirectory() as t:
    subprocess.run(["node", str(R / "tools/manual_screens.mjs"), t], check=True)
    for f in sorted(Path(t).glob("*.raw")):
        b = f.read_bytes(); im = Image.frombytes("P", (120, 120), b[:14400]); im.putpalette(b[14400:]); im.resize((240, 240), 0).save(R / f"docs/img/m-{f.stem}.png", bits=8)
