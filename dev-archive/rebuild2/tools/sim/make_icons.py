"""make_icons.py -- the two Desktop icons for Village's one-click starts (2026-12-06, Tefa: "make 2 different shortcuts on the
desktop, if possible change the VR shortcut icon to wear VR headset"). Our own drawings, nothing of the game's:
    vr_headset.ico   a VR headset (the real headset start, vr_start.bat)
    evp_robot.ico    a robot's head on a monitor (the pretend headset with the robot and Enhanced VR Presence, evp_start.bat)
    python make_icons.py      writes both into icons/ beside this file
"""
import os
from PIL import Image, ImageDraw

HERE = os.path.dirname(os.path.abspath(__file__))
OUT = os.path.join(HERE, "icons")
S = 256                                      # drawn big, the .ico carries 256 down to 16
BLOOD = (150, 18, 22, 255); DARK = (24, 24, 28, 255); STEEL = (70, 74, 84, 255); LENS = (110, 200, 255, 255); GLOW = (200, 240, 255, 255)

def headset():
    im = Image.new("RGBA", (S, S), (0, 0, 0, 0)); d = ImageDraw.Draw(im)
    d.ellipse([18, 18, S - 18, S - 18], fill=BLOOD)                                   # the round backing
    d.rounded_rectangle([24, 96, 52, 136], 10, fill=DARK)                             # the strap ends
    d.rounded_rectangle([S - 52, 96, S - 24, 136], 10, fill=DARK)
    d.rounded_rectangle([44, 70, S - 44, 170], 34, fill=DARK, outline=STEEL, width=6)  # the visor
    d.rounded_rectangle([62, 86, S - 62, 154], 26, fill=(34, 36, 42, 255))
    for cx in (98, S - 98):                                                          # the two lenses
        d.ellipse([cx - 26, 94, cx + 26, 146], fill=LENS)
        d.ellipse([cx - 14, 104, cx + 2, 120], fill=GLOW)
    d.polygon([(S // 2 - 16, 170), (S // 2 + 16, 170), (S // 2 + 8, 150), (S // 2 - 8, 150)], fill=(34, 36, 42, 255))   # the nose cut
    d.rounded_rectangle([84, 170, S - 84, 186], 8, fill=STEEL)                       # the face foam
    return im

def robot():
    im = Image.new("RGBA", (S, S), (0, 0, 0, 0)); d = ImageDraw.Draw(im)
    d.ellipse([18, 18, S - 18, S - 18], fill=(20, 70, 34, 255))                       # the backing, the app's green
    d.rounded_rectangle([46, 52, S - 46, 182], 16, fill=DARK, outline=(96, 255, 128, 255), width=6)   # the monitor
    d.rectangle([110, 182, 146, 204], fill=STEEL); d.rounded_rectangle([84, 200, 172, 214], 6, fill=STEEL)
    d.rounded_rectangle([88, 78, 168, 156], 14, fill=(150, 156, 170, 255))            # the robot's head
    d.line([128, 78, 128, 62], fill=(150, 156, 170, 255), width=6); d.ellipse([120, 54, 136, 70], fill=(240, 190, 60, 255))
    for cx in (108, 148): d.ellipse([cx - 11, 98, cx + 11, 120], fill=(96, 255, 128, 255))
    d.rounded_rectangle([104, 132, 152, 142], 4, fill=DARK)
    return im

if __name__ == "__main__":
    os.makedirs(OUT, exist_ok=True)
    sizes = [(256, 256), (128, 128), (64, 64), (48, 48), (32, 32), (16, 16)]
    headset().save(os.path.join(OUT, "vr_headset.ico"), sizes=sizes)
    robot().save(os.path.join(OUT, "evp_robot.ico"), sizes=sizes)
    headset().save(os.path.join(OUT, "vr_headset.png")); robot().save(os.path.join(OUT, "evp_robot.png"))
    print("icons written to", OUT)
