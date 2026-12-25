"""card_gm79.py -- RE8-246: the GM 79's ink drawing, drawn by this script (the picture maker does not know the gun: it draws rifles).

    python card_gm79.py        writes cards/gm79.png (grey, 1344 x 768), in the look of the other drawings: clean outlines, engraved shading lines
"""
import os
import numpy as np
from PIL import Image, ImageDraw

W, H, Z = 1344, 768, 2          # drawn at twice the size, then halved
OUT = os.path.join(os.path.dirname(os.path.abspath(__file__)), "cards", "gm79.png")
im = Image.new("L", (W * Z, H * Z), 255); y, x = np.mgrid[0:H * Z, 0:W * Z].astype(float) / Z


def z(points): return [(a * Z, b * Z) for a, b in points]


def curve(points, steps=24):    # a smooth closed line through the points
    p = np.array(points, float); n = len(p); out = []
    for i in range(n):
        a, b, c, d = p[i - 1], p[i], p[(i + 1) % n], p[(i + 2) % n]
        for t in np.linspace(0, 1, steps, endpoint=False):
            out.append(tuple(0.5 * (2 * b + (c - a) * t + (2 * a - 5 * b + 4 * c - d) * t * t + (3 * b - a - 3 * c + d) * t ** 3)))
    return out


def part(points, shade, gap=6.0, slope=0.0, outline=4.5):
    """a piece: white, engraved with lines whose thickness follows shade(x, y) 0..1, a clean outline round it"""
    global im
    m = Image.new("L", im.size, 0); ImageDraw.Draw(m).polygon(z(points), fill=255)
    dark = np.clip(shade(x, y), 0, 0.92); phase = ((y + slope * x) / gap) % 1.0
    ink = np.where(phase < dark, 25, 255).astype(np.uint8)
    im = Image.composite(Image.fromarray(ink), im, m)
    ImageDraw.Draw(im).line(z(list(points) + [points[0], points[1]]), fill=20, width=int(outline * Z), joint="curve")


def tube(top, bottom, base=0.12):          # a round thing lying flat: light above the middle, dark at its under side
    return lambda x, y: base + 0.75 * np.clip((y - top) / (bottom - top) - 0.42, 0, 1) ** 1.3 * 1.9 + 0.25 * np.clip(0.16 - (y - top) / (bottom - top), 0, 1) * 5


def wood(x, y): return 0.16 + 0.10 * np.sin(x / 23.0 + 3 * np.sin(y / 31.0)) + 0.35 * np.clip((y - 400) / 170, 0, 1)


part(curve([(118, 392), (240, 372), (345, 372), (430, 344), (512, 340), (520, 420), (470, 442), (395, 470), (300, 528), (205, 566), (138, 572), (122, 480)]), wood, 6.5, 0.12)     # stock
part([(112, 388), (128, 388), (148, 574), (130, 576)], lambda x, y: 0.75 + 0 * x, 5)                                                                                               # butt plate
part([(690, 392), (690, 452), (880, 446), (925, 424), (940, 392)], wood, 6.5, 0.05)                                                                                               # fore-end
part([(505, 334), (520, 318), (690, 318), (690, 432), (640, 440), (520, 430)], lambda x, y: 0.22 + 0.4 * np.clip((y - 370) / 70, 0, 1), 5)                                       # receiver
part([(688, 292), (1180, 292), (1180, 396), (688, 396)], tube(292, 396), 5.2)                                                                                                    # the fat barrel
part([(1172, 284), (1206, 284), (1206, 404), (1172, 404)], tube(284, 404, 0.3), 5.2)                                                                                             # muzzle ring
part([(850, 292), (850, 278), (980, 278), (980, 292)], lambda x, y: 0.35 + 0 * x, 5, 0, 3.5)                                                                                       # sight base
part([(868, 278), (872, 196), (912, 196), (916, 278)], lambda x, y: 0.10 + 0 * x, 7, 0, 3.5)                                                                                       # the leaf sight, up
part([(1140, 292), (1146, 266), (1158, 266), (1162, 292)], lambda x, y: 0.8 + 0 * x, 5, 0, 3)                                                                                     # front sight
part([(560, 318), (590, 298), (632, 298), (612, 318)], lambda x, y: 0.55 + 0 * x, 5, 0, 3.5)                                                                                        # the latch that opens it
d = ImageDraw.Draw(im)
d.arc([500 * Z, 392 * Z, 624 * Z, 500 * Z], 0, 180, fill=20, width=7 * Z); d.line(z([(566, 432), (560, 456), (548, 478)]), fill=20, width=8 * Z, joint="curve")                      # guard, trigger
for a, b, r in ((672, 412, 9), (560, 372, 6), (640, 372, 6), (760, 424, 6)):                                                                                                        # hinge, screws
    d.ellipse([(a - r) * Z, (b - r) * Z, (a + r) * Z, (b + r) * Z], fill=255, outline=20, width=3 * Z)
    d.line(z([(a - r * 0.6, b - r * 0.4), (a + r * 0.6, b + r * 0.4)]), fill=20, width=2 * Z)
d.line(z([(884, 214), (900, 214)]), fill=20, width=3 * Z); d.line(z([(880, 236), (904, 236)]), fill=20, width=3 * Z); d.line(z([(878, 258), (908, 258)]), fill=20, width=3 * Z)
im.resize((W, H), Image.LANCZOS).save(OUT); print("cards/gm79.png")
