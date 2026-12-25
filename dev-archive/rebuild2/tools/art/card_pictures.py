"""card_pictures.py -- RE8-246 T3: the approved look (tools/art/tablets_mock.py) cut into one picture per card.

  python card_pictures.py <rebuild2/tools/art folder> <out folder>     (or --lines: the card lines for tablets.txt)
Then card_files.py --template card_template.mdf2.19 --out ../../models/cards card_<name>=<picture> ... makes the two files each.
A weapon with a drawing in tools/art/cards/<file name>.png gets it; without one its card shows the name alone.
Uses the mock-up's own paper, frame and ink functions, so the cards look as Tefa approved them. On a card: the frame, the weapon, its
name. NOT on it: the rounds and the holster spot (they change in play; a picture cannot). Also the empty card and the back sheet.
"""
import os, sys
art_dir, out = sys.argv[1], sys.argv[2]
sys.dont_write_bytecode = True
sys.path.insert(0, art_dir)
from PIL import Image, ImageDraw        # noqa: E402
import tablets_mock as T                # noqa: E402

W, H = 768, 1024                        # 3 : 4, twice what the mock-up had to the centimetre
# file name: (the name on the card, the item's number in the game: tablets.txt names the card by it; None = no weapon)
CARDS = {
    "lemi": ("LEMI", 97158149), "m1911": ("M1911", 2735256250), "v61": ("V61 Custom", 1157345091), "usmai": ("USM-AI", 3132227914),
    "stake": ("S.T.A.K.E.", 3875003266), "samurai": ("Samurai Edge", 949611560), "f2": ("F2 Rifle", 4186049118), "wcx": ("WCX", 3003110346),
    "dragoon": ("Dragoon", 2146816802), "syg12": ("SYG-12", 241847407), "w870": ("W870 TAC", 738899953), "m1897": ("M1897", 2838037082),
    "gm79": ("GM 79", 2576167331), "wolfsbane": ("M1851 Wolfsbane", 331140406), "handcannon": ("Handcannon PZ", 634755339),
    "knife": ("Knife", 2292458104), "empty": ("Empty", None),
}
if out == "--lines":                    # the lines tablets.txt needs, one per weapon
    print("\n".join("card%d %s" % (n, key) for key, (_, n) in CARDS.items() if n)); sys.exit(0)
os.makedirs(out, exist_ok=True)
for i, (key, (name, _)) in enumerate(CARDS.items()):
    card = T.paper((W, H), T.LIT, 10 + i); d = ImageDraw.Draw(card)
    T.frame(d, (8, 8, W - 9, H - 9), T.GOLD, 2)
    src = os.path.join(art_dir, "cards", key + ".png")
    drawn = os.path.exists(src)
    if drawn:
        a = T.art(src, (W - 150, H - 300)); card.paste(Image.new("RGB", a.size, T.INK), ((W - a.width) // 2, 70 + (H - 300 - a.height) // 2), a)
    size = 80
    while size > 30 and d.textlength(name, font=T.font("georgiai.ttf", size)) > W - 130: size -= 2
    # no drawing yet: the name stands in the middle of the card
    d.text((W / 2, H - 130 if drawn or key == "empty" else H / 2), name, font=T.font("georgiai.ttf", size), fill=T.FAINT if key == "empty" else T.INK, anchor="mm")
    card.save(os.path.join(out, "card_%s.png" % key))
sheet = T.paper((T.W, T.H), T.SHEET, 1, 5.0); d = ImageDraw.Draw(sheet)      # the mock-up's own sheet and line
T.frame(d, (18, 18, T.W - 18, T.H - 18), T.GOLD, 2)
d.text((T.W / 2, 78), "What will it be, Ethan?", font=T.font("georgiai.ttf", 50), fill=T.INK, anchor="mm")
sheet.save(os.path.join(out, "card_sheet.png"))
print("wrote", len(CARDS) + 1, "pictures")
