#!/usr/bin/env python3
"""Build macOS .icns from the generated base icon: squircle mask + iconset."""
import os
import subprocess
import sys
from PIL import Image

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
BASE = sys.argv[1] if len(sys.argv) > 1 else os.path.join(
    ROOT, "vibe_images", "xinsta_icon_base_1797776214922_9890d1c6.png")
ICNS = sys.argv[2] if len(sys.argv) > 2 else os.path.join(ROOT, "packaging", "AppIcon.icns")
OUT = ICNS + ".iconset"
S = 1024

img = Image.open(BASE).convert("RGBA").resize((S, S), Image.LANCZOS)

# Apple-style continuous corner: superellipse |x|^n + |y|^n = 1, n=5
mask = Image.new("L", (S, S), 0)
px = mask.load()
a = S / 2.0
n = 5.0
for y in range(S):
    dy = abs((y + 0.5 - a) / a) ** n
    for x in range(S):
        dx = abs((x + 0.5 - a) / a) ** n
        if dx + dy <= 1.0:
            px[x, y] = 255
        elif dx + dy <= 1.02:
            px[x, y] = int(255 * max(0.0, (1.02 - (dx + dy)) / 0.02))
img.putalpha(mask)

os.makedirs(OUT, exist_ok=True)
sizes = [(16, "16x16"), (32, "16x16@2x"), (32, "32x32"), (64, "32x32@2x"),
         (128, "128x128"), (256, "128x128@2x"), (256, "256x256"),
         (512, "256x256@2x"), (512, "512x512"), (1024, "512x512@2x")]
for s, name in sizes:
    img.resize((s, s), Image.LANCZOS).save(os.path.join(OUT, f"icon_{name}.png"))
subprocess.run(["iconutil", "-c", "icns", OUT, "-o", ICNS], check=True)
print("wrote", ICNS)