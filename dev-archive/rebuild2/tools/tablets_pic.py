import sys
from PIL import Image, ImageDraw, ImageFont, ImageFilter

WALL, GOLD, CARD, LIT, INK, CREAM = (74, 16, 14), (176, 140, 72), (198, 182, 152), (240, 230, 204), (48, 32, 20), (232, 214, 170)
W, H = 1920, 1000
im = Image.new("RGB", (W, H), (14, 12, 12))
d = ImageDraw.Draw(im)

def font(size, italic=False):
    for n in (["georgiai.ttf", "georgiaz.ttf"] if italic else ["georgia.ttf"]) + ["arial.ttf"]:
        try: return ImageFont.truetype(n, size)
        except Exception: pass
    return ImageFont.load_default()

def rifle(cx, cy, s, col):   # upright, muzzle up
    d.rectangle([cx - 4 * s, cy - 95 * s, cx + 4 * s, cy - 10 * s], fill=col)             # barrel
    d.rectangle([cx - 9 * s, cy - 30 * s, cx + 9 * s, cy + 40 * s], fill=col)              # receiver
    d.polygon([(cx - 9 * s, cy + 40 * s), (cx + 9 * s, cy + 40 * s), (cx + 16 * s, cy + 100 * s), (cx - 4 * s, cy + 100 * s)], fill=col)  # stock
    d.rectangle([cx + 9 * s, cy - 5 * s, cx + 24 * s, cy + 12 * s], fill=col)               # magazine
    d.rectangle([cx - 20 * s, cy - 40 * s, cx - 11 * s, cy + 20 * s], fill=col)             # scope

def pistol(cx, cy, s, col):
    d.rectangle([cx - 45 * s, cy - 22 * s, cx + 45 * s, cy + 2 * s], fill=col)
    d.polygon([(cx + 12 * s, cy + 2 * s), (cx + 42 * s, cy + 2 * s), (cx + 52 * s, cy + 60 * s), (cx + 24 * s, cy + 60 * s)], fill=col)
    d.arc([cx - 8 * s, cy - 2 * s, cx + 20 * s, cy + 26 * s], 0, 180, fill=col, width=int(4 * s))

def shotgun(cx, cy, s, col):
    d.rectangle([cx - 5 * s, cy - 95 * s, cx + 5 * s, cy + 20 * s], fill=col)
    d.rectangle([cx + 6 * s, cy - 60 * s, cx + 14 * s, cy + 5 * s], fill=col)
    d.rectangle([cx - 8 * s, cy - 5 * s, cx + 8 * s, cy + 40 * s], fill=col)
    d.polygon([(cx - 8 * s, cy + 40 * s), (cx + 8 * s, cy + 40 * s), (cx + 14 * s, cy + 100 * s), (cx - 6 * s, cy + 100 * s)], fill=col)

def knife(cx, cy, s, col):
    d.polygon([(cx - 6 * s, cy + 10 * s), (cx + 6 * s, cy + 10 * s), (cx + 2 * s, cy - 70 * s)], fill=col)
    d.rectangle([cx - 14 * s, cy + 10 * s, cx + 14 * s, cy + 16 * s], fill=col)
    d.rectangle([cx - 5 * s, cy + 16 * s, cx + 5 * s, cy + 60 * s], fill=col)

def tablet(cx, cy, w, h, name, spot, draw, lit=False):
    k = 1.15 if lit else 1.0
    w, h = w * k, h * k
    if lit:
        glow = Image.new("RGB", (W, H), (0, 0, 0)); g = ImageDraw.Draw(glow)
        g.rectangle([cx - w / 2 - 14, cy - h / 2 - 14, cx + w / 2 + 14, cy + h / 2 + 14], fill=(150, 110, 40))
        glow = glow.filter(ImageFilter.GaussianBlur(18))
        im.paste(Image.composite(glow, im, glow.convert("L").point(lambda v: min(255, v * 2))))
    d.rectangle([cx - w / 2, cy - h / 2, cx + w / 2, cy + h / 2], fill=WALL, outline=GOLD, width=5)
    m = 16 * k
    d.rectangle([cx - w / 2 + m, cy - h / 2 + m, cx + w / 2 - m, cy + h / 2 - m], fill=LIT if lit else CARD, outline=GOLD, width=2)
    f = font(int(19 * k), True)
    d.text((cx, cy - h / 2 + m + 16 * k), spot, fill=WALL, font=f, anchor="mm")
    d.text((cx, cy + h / 2 - m - 16 * k), name, fill=INK, font=font(int(20 * k)), anchor="mm")
    # the gun "floats in front": a soft shadow on the card, the gun itself a little off it
    sc = (0.82 if draw in (rifle, shotgun) else 1.25) * k
    draw(cx + 7, cy + 9, sc, (150, 135, 110) if not lit else (185, 172, 148))
    draw(cx, cy, sc, (30, 30, 34))

def hand(x, y):
    d.ellipse([x - 26, y - 26, x + 26, y + 26], outline=(230, 230, 230), width=3)
    d.text((x, y), "B", fill=(230, 230, 230), font=font(26), anchor="mm")

T = font(34, True); S = font(22)
# ---- A: two by two, like the holster spots
d.text((480, 46), "A   two by two, like the holsters", fill=CREAM, font=T, anchor="mm")
ax, ay, tw, th, gx, gy = 480, 500, 190, 300, 135, 185
tablet(ax - gx, ay - gy, tw, th, "LEMI", "left shoulder", pistol)
tablet(ax + gx, ay - gy, tw, th, "F2 Rifle", "right shoulder", rifle, lit=True)
tablet(ax - gx, ay + gy, tw, th, "Knife", "left hip", knife)
tablet(ax + gx, ay + gy, tw, th, "M1897", "right hip", shotgun)
hand(ax, ay); d.line([ax + 22, ay - 22, ax + 70, ay - 85], fill=(230, 230, 230), width=3)
d.polygon([(ax + 70, ay - 85), (ax + 52, ay - 78), (ax + 64, ay - 66)], fill=(230, 230, 230))
d.text((480, 950), "hold B, move the hand towards one (up-right here), let go", fill=CREAM, font=S, anchor="mm")
# ---- B: a row
d.line([960, 90, 960, 920], fill=(70, 60, 50), width=2)
d.text((1440, 46), "B   a row", fill=CREAM, font=T, anchor="mm")
bx, by = 1440, 470
for i, (n, sp, fn) in enumerate([("LEMI", "left shoulder", pistol), ("Knife", "left hip", knife), ("M1897", "right hip", shotgun), ("F2 Rifle", "right shoulder", rifle)]):
    tablet(bx + (i - 1.5) * 215, by, tw, th, n, sp, fn, lit=(i == 3))
hand(bx, by + 290); d.line([bx + 26, by + 290, bx + 300, by + 290], fill=(230, 230, 230), width=3)
d.polygon([(bx + 300, by + 290), (bx + 282, by + 280), (bx + 282, by + 300)], fill=(230, 230, 230))
d.text((1440, 950), "hold B, move the hand left or right along the row, let go", fill=CREAM, font=S, anchor="mm")
im.save(sys.argv[1]); print(sys.argv[1])
