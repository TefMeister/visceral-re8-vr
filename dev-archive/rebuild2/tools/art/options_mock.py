"""options_mock.py -- RE8-234: the picture shown to Tefa before the VR options screen is built (2026-12-29, second design).
    python options_mock.py <out.png> [lit list entry 0..] [lit row 0..]
Tefa, 2026-12-29: "like the game's own options menu, things listed on the left and settings on the right, no 3 tabs ... just made to
look like the Duke's emporium colours and font"; and "make it so that the design itself can be changed, i mean the Duke's emporium
style background, i think i wanna mess around with it a little more to add more little details and engravings".

THE LOOK IS PICTURE FILES (RE8-360): the folder options_skin/ beside this script holds the look as plain pictures anyone can paint on:
    sheet.png        the whole background (the list's column on the left, the settings' field on the right)
    entry.png / entry_lit.png      one line of the list on the left, plain and lit
    row.png / row_lit.png          one setting's strip on the right, plain and lit
    knob.png         the slider's knob (see-through corners are fine HERE; the game's piece is cut to its shape as a model)
A file that is missing is made in the first look (the weapon cards': sand, gold frames) and written there, so there is always a
starting picture. The lettering, the scales and the marks are drawn over them by this script; the real maker (options_pictures.py,
plan step 1) will do the same, so a repainted skin needs one run of the maker and nothing else.
The rows here are the design note's list (modding-notes 2026-12-29c section 7); the real maker reads them from the one settings table.
"""
import os, sys
from PIL import Image, ImageDraw, ImageFilter
from tablets_mock import CARD, LIT, INK, FAINT, GOLD, SHEET, font, paper, frame

SKIN = os.path.join(os.path.dirname(os.path.abspath(__file__)), "options_skin")
W, H = 2000, 1240
LIST_X, LIST_W, ENTRY_H, ENTRY_GAP, TOP = 70, 520, 96, 16, 210
ROW_X, ROW_W, ROW_H, ROW_GAP = 650, 1280, 118, 14
SCALE_X0, SCALE_X1 = 700, 1150            # the slider's scale inside a strip
# the list on the left; each entry's settings on the right: (label, kind, value, low, high, small words)
MENU = [
    ("Hand smoothing", [
        ("Right hand", "slider", 4, 0, 10, "the gun hand, every gun; 0 = off"),
        ("Left hand", "slider", 4, 0, 10, "while it steers a long gun; 0 = off"),
        ("Pistols and revolvers", "onoff", 1, 0, 1, "one-hand guns"),
        ("Melee weapons", "onoff", 0, 0, 1, "the knife"),
        ("Throwables", "onoff", 0, 0, 1, "pipe bomb, mine, flask"),
        ("Bare hands", "onoff", 0, 0, 1, "nothing held")]),
    ("Rumble", [("Rumble strength", "slider", 8, 0, 15, "0 = none")]),
    ("Brightness and colour", [
        ("Steady brightness", "onoff", 1, 0, 1, "off = the game's own, drifting"),
        ("Brightness", "slider", 6, 0, 10, "darker to brighter"),
        ("Contrast", "slider", 4, 0, 8, "the game's own is the second mark"),
        ("The game's colour tint", "onoff", 0, 0, 1, "per area, as the flat game has it")]),
]


def skin(name, make):
    os.makedirs(SKIN, exist_ok=True); p = os.path.join(SKIN, name)
    if not os.path.exists(p): make().save(p)
    return Image.open(p).convert("RGBA")


def sheet():
    im = paper((W, H), SHEET, 1, 5.0); d = ImageDraw.Draw(im); frame(d, (18, 18, W - 18, H - 18), GOLD, 2)
    d.line((LIST_X + LIST_W + 30, 150, LIST_X + LIST_W + 30, H - 120), fill=GOLD, width=3)       # the list | the settings
    d.line((60, 150, W - 60, 150), fill=GOLD, width=3)
    return im


def plate(size, colour, seed, thick):
    im = paper(size, colour, seed, 5.0); ImageDraw.Draw(im).rectangle((3, 3, size[0] - 4, size[1] - 4), outline=GOLD, width=thick); return im


def knob():
    im = Image.new("RGBA", (44, 64), (0, 0, 0, 0)); ImageDraw.Draw(im).polygon([(22, 1), (43, 32), (22, 63), (1, 32)], fill=GOLD, outline=INK); return im


def strip(row, on):
    label, kind, value, low, high, small = row
    im = skin("row_lit.png" if on else "row.png", lambda: plate((ROW_W, ROW_H), LIT if on else CARD, 61 if on else 60, 5 if on else 3)).copy()
    d = ImageDraw.Draw(im); y = ROW_H // 2
    d.text((40, y - 14), label, font=font("georgiai.ttf", 42), fill=INK, anchor="lm")
    d.text((42, y + 32), small, font=font("georgiai.ttf", 24), fill=FAINT, anchor="lm")
    if kind == "slider":
        n = high - low
        d.line((SCALE_X0, y, SCALE_X1, y), fill=FAINT, width=4)
        for i in range(n + 1):
            x = SCALE_X0 + (SCALE_X1 - SCALE_X0) * i / n; big = i % 5 == 0 or i == n
            d.line((x, y - (16 if big else 9), x, y + (16 if big else 9)), fill=FAINT, width=3)
        d.text((SCALE_X0 - 24, y), "0", font=font("georgiai.ttf", 30), fill=FAINT, anchor="rm")
        d.text((SCALE_X1 + 24, y), "+", font=font("georgiai.ttf", 34), fill=FAINT, anchor="lm")
        kx = int(SCALE_X0 + (SCALE_X1 - SCALE_X0) * (value - low) / n)
        d.rectangle((SCALE_X0, y - 7, kx, y + 7), fill=INK)                    # the dark bar: a piece of its own in the game, stretched
        k = skin("knob.png", knob); im.paste(k, (kx - k.width // 2, y - k.height // 2), k)   # the knob: a piece of its own, moved
    else:
        for i, word in enumerate(("Off", "On")):
            x = SCALE_X0 + 110 + i * 250
            d.text((x, y - 4), word, font=font("georgiai.ttf", 42), fill=INK if value == i else FAINT, anchor="mm")
            if value == i: d.rectangle((x - 64, y + 28, x + 64, y + 37), fill=GOLD, outline=INK)   # the mark under the chosen word: a moved piece
    return im


def drop(page, im, x, y, lit):
    g = 10 if lit else 0
    if lit: im = im.resize((im.width + 2 * g, im.height + 2 * g), Image.LANCZOS)                 # the lit piece stands nearer: it looks bigger
    sh = Image.new("L", page.size, 0); ImageDraw.Draw(sh).rectangle((x - g + 8, y - g + 12, x - g + im.width + 8, y - g + im.height + 12), fill=150 if lit else 80)
    page.paste(Image.new("RGB", page.size, (60, 42, 24)), (0, 0), sh.filter(ImageFilter.GaussianBlur(12))); page.paste(im, (x - g, y - g), im)


def main(out, entry, lit):
    page = skin("sheet.png", sheet).convert("RGB"); d = ImageDraw.Draw(page)
    d.text((W / 2, 86), "VR options", font=font("georgiai.ttf", 62), fill=INK, anchor="mm")
    for i, (name, _) in enumerate(MENU):
        on = i == entry
        im = skin("entry_lit.png" if on else "entry.png", lambda: plate((LIST_W, ENTRY_H), LIT if on else CARD, 41 if on else 40, 5 if on else 2)).copy()
        ImageDraw.Draw(im).text((36, ENTRY_H / 2 - 2), name, font=font("georgiai.ttf", 42), fill=INK if on else FAINT, anchor="lm")
        drop(page, im, LIST_X, TOP + i * (ENTRY_H + ENTRY_GAP), on)
    for r, row in enumerate(MENU[entry][1]):
        drop(page, strip(row, r == lit), ROW_X, TOP + r * (ROW_H + ROW_GAP), r == lit)
    d = ImageDraw.Draw(page)
    d.text((W / 2, H - 62), "left stick: the list      right stick  up / down: the setting   left / right: change it      A: on / off      B: back",
           font=font("georgiai.ttf", 30), fill=FAINT, anchor="mm")
    page.save(out, quality=88); print("wrote", out.replace("\\", "/").split("/")[-1], page.size)


if __name__ == "__main__":
    main(sys.argv[1], int(sys.argv[2]) if len(sys.argv) > 2 else 0, int(sys.argv[3]) if len(sys.argv) > 3 else 0)
