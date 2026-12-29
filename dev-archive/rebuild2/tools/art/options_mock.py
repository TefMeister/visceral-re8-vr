"""options_mock.py -- RE8-234: the picture shown to Tefa before the VR options screen is built (2026-12-29).
    python options_mock.py <out.png> [tab 0..1] [lit row 0..]
The weapon cards' look (tablets_mock.py: sand sheet, gold frames, dark brown ink, Georgia Italic). Wider than tall. Every row is a strip
of its own, as the game will have it (a piece per row: the lit one comes nearer and grows, like a lit card); the knob and the dark bar are
pieces of their own that the code moves and stretches; everything else on a strip is its baked picture.
The rows here are the design note's first list (modding-notes 2026-12-29c); the real maker will read them from the one settings table.
"""
import sys
from PIL import Image, ImageDraw, ImageFilter
from tablets_mock import CARD, LIT, INK, FAINT, GOLD, SHEET, font, paper, frame

W, H = 1800, 1240
ROW_W, ROW_H, ROW_GAP, ROW_Y0 = 1560, 132, 22, 300
SCALE_X0, SCALE_X1 = 760, 1420            # the slider's scale inside a strip
TABS = ["Hands and guns", "Picture"]
# (label, kind, value, low, high, small words)   kind: slider | onoff
ROWS = [
    [("Right hand smoothing", "slider", 4, 0, 10, "the gun hand, every gun; 0 = off"),
     ("Left hand smoothing", "slider", 4, 0, 10, "while it steers a long gun; 0 = off"),
     ("Pistols and revolvers smoothed", "onoff", 1, 0, 1, "off = one-hand guns follow the hand raw"),
     ("Rumble strength", "slider", 8, 0, 15, "0 = none")],
    [("Steady brightness", "onoff", 1, 0, 1, "off = the game's own, drifting"),
     ("Brightness", "slider", 6, 0, 10, "darker to brighter"),
     ("Contrast", "slider", 4, 0, 8, "the game's own is at the second mark"),
     ("The game's colour tint", "onoff", 0, 0, 1, "per area, as the flat game has it")],
]


def strip(row, on, seed):
    label, kind, value, low, high, small = row
    g = 10 if on else 0
    size = (ROW_W + 2 * g, ROW_H + 2 * g)
    im = paper(size, LIT if on else CARD, seed, 5.0); d = ImageDraw.Draw(im)
    d.rectangle((3, 3, size[0] - 4, size[1] - 4), outline=GOLD, width=5 if on else 3)
    d.text((44 + g, size[1] / 2 - 16), label, font=font("georgiai.ttf", 44), fill=INK, anchor="lm")
    d.text((46 + g, size[1] / 2 + 34), small, font=font("georgiai.ttf", 25), fill=FAINT, anchor="lm")
    y = size[1] // 2
    x0, x1 = SCALE_X0 + g, SCALE_X1 + g
    if kind == "slider":
        n = high - low
        d.line((x0, y, x1, y), fill=FAINT, width=4)
        for i in range(n + 1):
            x = x0 + (x1 - x0) * i / n; big = i % 5 == 0 or i == n
            d.line((x, y - (16 if big else 9), x, y + (16 if big else 9)), fill=FAINT, width=3)
        d.text((x0 - 26, y), "0" if low == 0 else "-", font=font("georgiai.ttf", 30), fill=FAINT, anchor="rm")
        d.text((x1 + 26, y), "+", font=font("georgiai.ttf", 34), fill=FAINT, anchor="lm")
        kx = x0 + (x1 - x0) * (value - low) / n
        d.rectangle((x0, y - 7, kx, y + 7), fill=INK)                                   # the dark bar: a piece of its own, stretched
        d.polygon([(kx, y - 30), (kx + 20, y), (kx, y + 30), (kx - 20, y)], fill=GOLD, outline=INK)   # the knob: a piece of its own, moved
    else:
        for i, word in enumerate(("Off", "On")):
            x = x0 + 150 + i * 330
            d.text((x, y - 4), word, font=font("georgiai.ttf", 44), fill=INK if value == i else FAINT, anchor="mm")
            if value == i: d.rectangle((x - 70, y + 30, x + 70, y + 40), fill=GOLD, outline=INK)   # the mark under the chosen word: the same moved piece
    return im, g


def main(out, tab, lit):
    page = paper((W, H), SHEET, 1, 5.0); d = ImageDraw.Draw(page); frame(d, (18, 18, W - 18, H - 18), GOLD, 2)
    d.text((W / 2, 84), "VR options", font=font("georgiai.ttf", 60), fill=INK, anchor="mm")
    tw = 520
    for i, name in enumerate(TABS):
        x = W / 2 + (i - (len(TABS) - 1) / 2) * (tw + 30) - tw / 2; on = i == tab
        t = paper((tw, 86), LIT if on else CARD, 40 + i, 5.0); td = ImageDraw.Draw(t)
        td.rectangle((2, 2, tw - 3, 83), outline=GOLD, width=5 if on else 2)
        td.text((tw / 2, 40), name, font=font("georgiai.ttf", 40), fill=INK if on else FAINT, anchor="mm")
        page.paste(t, (int(x), 150 - (8 if on else 0)))
    for r, row in enumerate(ROWS[tab]):
        on = r == lit; im, g = strip(row, on, 60 + r)
        x, y = (W - ROW_W) // 2 - g, ROW_Y0 + r * (ROW_H + ROW_GAP) - g
        sh = Image.new("L", page.size, 0); ImageDraw.Draw(sh).rectangle((x + 8, y + 12, x + im.width + 8, y + im.height + 12), fill=150 if on else 80)
        page.paste(Image.new("RGB", page.size, (60, 42, 24)), (0, 0), sh.filter(ImageFilter.GaussianBlur(12))); page.paste(im, (x, y))
    d.text((W / 2, H - 150), "right stick  up / down: the row     left / right: change it     A: on / off", font=font("georgiai.ttf", 32), fill=FAINT, anchor="mm")
    d.text((W / 2, H - 100), "left stick  left / right: the next tab     B: close, everything is kept", font=font("georgiai.ttf", 32), fill=FAINT, anchor="mm")
    page.save(out); print("wrote", out.replace("\\", "/").split("/")[-1], page.size)


if __name__ == "__main__":
    main(sys.argv[1], int(sys.argv[2]) if len(sys.argv) > 2 else 0, int(sys.argv[3]) if len(sys.argv) > 3 else 0)
