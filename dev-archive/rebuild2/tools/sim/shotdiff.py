"""shotdiff.py -- did something appear in Village's window? (2026-12-09, the zone spheres.) Takes a picture of the game's
window (gameshot.py: from outside, never brought forward) and counts the pixels that differ from a kept base picture.

    python shotdiff.py base            keep the picture as the base
    python shotdiff.py diff [out.png]  pixels that changed by more than 24 of 255, and the box they lie in
"""
import os, sys
from PIL import Image, ImageChops
import gameshot

BASE = os.path.join(os.path.dirname(os.path.abspath(__file__)), "__pycache__", "shotdiff_base.png")

def diff(save=None):
    img, _ = gameshot.grab()
    base = Image.open(BASE).convert("RGB")
    d = ImageChops.difference(img.convert("RGB"), base).convert("L").point(lambda v: 255 if v > 24 else 0)
    box = d.getbbox()
    n = sum(1 for v in d.getdata() if v)
    if save: img.save(save)
    return n, box

if __name__ == "__main__":
    if sys.argv[1] == "base":
        os.makedirs(os.path.dirname(BASE), exist_ok=True)
        gameshot.grab()[0].save(BASE); print("base kept")
    else:
        n, box = diff(sys.argv[2] if len(sys.argv) > 2 else None)
        print("changed pixels:", n, "box:", box)
