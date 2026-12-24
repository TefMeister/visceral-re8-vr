"""tablets_mock.py -- RE8-246: the picture shown to Tefa before the weapon tablets are built (2026-12-25).
    python tablets_mock.py <out.png> <right shoulder.png> <right hip.png> <left hip.png|-> <left shoulder.png> [lit 0..3]
Two by two like the holsters (seen from the player: left shoulder up left, right shoulder up right, left hip down left, right hip down
right). The colours, frames and lettering are the old VR options Emporium's (native/lua/visceral_re8_emporium.lua: sand cards, gold
frames, dark brown ink), on a sand sheet, no red wall. A weapon picture = dark ink on white: the white becomes the card.
"""
import sys
from PIL import Image, ImageChops, ImageDraw, ImageFilter, ImageFont
import numpy as np
from scipy import ndimage

CARD, LIT, INK, FAINT, GOLD, SHEET = (0xC6, 0xB6, 0x98), (0xF0, 0xE6, 0xCC), (0x30, 0x20, 0x14), (0x68, 0x54, 0x3C), (0xB0, 0x8C, 0x48), (0xE2, 0xD6, 0xB8)
W, H, CW, CH, GAP = 1180, 1560, 500, 660, 40
NAMES = ["LEMI", "M1897", "Empty", "Knife"]; SPOTS = ["Right shoulder", "Right hip", "Left hip", "Left shoulder"]; ROUNDS = ["10 + 30", "5 + 20", "", ""]
AT = [(1, 0), (1, 1), (0, 1), (0, 0)]


def font(n, size): return ImageFont.truetype("C:/Windows/Fonts/" + n, size)


def paper(size, colour, seed, rough=7.0):
    rng = np.random.default_rng(seed); w, h = size
    big = np.asarray(Image.fromarray(rng.integers(0, 255, (h // 60 + 2, w // 60 + 2), dtype=np.uint8)).resize(size, Image.BICUBIC), dtype=float) / 255 - 0.5
    fine = rng.normal(0, 1, (h, w)); y, x = np.mgrid[0:h, 0:w]; edge = np.minimum(np.minimum(x, w - x), np.minimum(y, h - y)) / 60.0
    shade = big * rough * 3 + fine * 2.2 - np.clip(1 - edge, 0, 1) ** 2 * 34
    return Image.fromarray(np.clip(np.array(colour)[None, None, :] + shade[..., None] * np.array([1, 0.95, 0.8]), 0, 255).astype(np.uint8), "RGB")


def frame(d, box, colour, k=1):
    x0, y0, x1, y1 = box
    d.rectangle(box, outline=colour, width=4 * k); d.rectangle((x0 + 12, y0 + 12, x1 - 12, y1 - 12), outline=colour, width=2)
    for cx, cy, sx, sy in ((x0, y0, 1, 1), (x1, y0, -1, 1), (x0, y1, 1, -1), (x1, y1, -1, -1)):      # a small corner ornament
        d.polygon([(cx + sx * 12, cy + sy * 44), (cx + sx * 44, cy + sy * 12), (cx + sx * 12, cy + sy * 12)], outline=colour, width=2)
        d.ellipse((cx + sx * 24 - 5, cy + sy * 24 - 5, cx + sx * 24 + 5, cy + sy * 24 + 5), fill=colour)


def art(path, box):
    im = Image.open(path).convert("L"); ink = ImageChops.invert(im); ink = ink.point(lambda v: 0 if v < 26 else min(255, int((v - 26) * 1.25)))
    near = np.asarray(ink.point(lambda v: 255 if v > 30 else 0).filter(ImageFilter.MaxFilter(15))) > 0      # the maker's loose specks: islands far smaller than the weapon
    lab, k = ndimage.label(near); area = ndimage.sum(near, lab, range(1, k + 1)); big = np.isin(lab, 1 + np.flatnonzero(area > 0.05 * area.max()))
    ink = Image.fromarray(np.where(big, np.asarray(ink), 0).astype(np.uint8)); ink = ink.crop(ink.getbbox())
    if ink.width > ink.height * 2.4 and box[1] > box[0]: ink = ink.rotate(90, expand=True)       # long guns stand upright, muzzle up
    k = min(box[0] / ink.width, box[1] / ink.height); return ink.resize((max(1, int(ink.width * k)), max(1, int(ink.height * k))), Image.LANCZOS)


def main(out, files, lit):
    page = paper((W, H), SHEET, 1, 5.0); d = ImageDraw.Draw(page); frame(d, (18, 18, W - 18, H - 18), GOLD, 2)
    d.text((W / 2, 78), "What will it be, stranger?", font=font("georgiai.ttf", 50), fill=INK, anchor="mm")
    for i, f in enumerate(files):
        col, row = AT[i]; x, y = (W - 2 * CW - GAP) // 2 + col * (CW + GAP), 140 + row * (CH + GAP); on = i == lit; g = 14 if on else 0
        size = (CW + 2 * g, CH + 2 * g); card = paper(size, LIT if on else CARD, 10 + i); cd = ImageDraw.Draw(card); frame(cd, (4, 4, size[0] - 5, size[1] - 5), GOLD, 2 if on else 1)
        if f != "-":
            a = art(f, (size[0] - 110, size[1] - 210)); card.paste(Image.new("RGB", a.size, INK), ((size[0] - a.width) // 2, 50 + (size[1] - 210 - a.height) // 2), a)
        cd.text((size[0] / 2, size[1] - 118), NAMES[i], font=font("georgiai.ttf", 46), fill=INK if f != "-" else FAINT, anchor="mm")
        cd.text((size[0] / 2, size[1] - 66), (ROUNDS[i] + "   " if ROUNDS[i] else "") + SPOTS[i], font=font("georgiai.ttf", 27), fill=FAINT, anchor="mm")
        sh = Image.new("L", page.size, 0); ImageDraw.Draw(sh).rectangle((x - g + 8, y - g + 12, x + CW + g + 8, y + CH + g + 12), fill=150 if on else 90)
        page.paste(Image.new("RGB", page.size, (60, 42, 24)), (0, 0), sh.filter(ImageFilter.GaussianBlur(14))); page.paste(card, (x - g, y - g))
    page.save(out); print("wrote", out.replace("\\", "/").split("/")[-1], page.size)


if __name__ == "__main__":
    if len(sys.argv) < 6: print(__doc__); sys.exit(1)
    main(sys.argv[1], sys.argv[2:6], int(sys.argv[6]) if len(sys.argv) > 6 else 0)
