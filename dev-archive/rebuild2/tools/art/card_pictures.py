"""card_pictures.py -- RE8-246 T3: the approved look (tools/art/tablets_mock.py) cut into one picture per card.

  python card_pictures.py <rebuild2/tools/art folder> <out folder>     (or --lines: the card lines for tablets.txt)
Then card_files.py --template card_template.mdf2.19 --out ../../models/cards card_<name>=<picture> ... makes the two files each.
A weapon with a drawing in tools/art/cards/<file name>.png gets it; without one its card shows the name alone.
Uses the mock-up's own paper, frame and ink functions, so the cards look as Tefa approved them. On a card: the frame, the weapon, its
name. NOT on it: the rounds (2026-12-25, Tefa: "add the ammo please": they stand on the card as live numbers, number_model.py; the card only has a
flat patch of paper for them, strip()) and the holster spot (told by the card's corner). Also the empty card and the back sheet.
"""
import os, sys
art_dir, out = sys.argv[1], sys.argv[2]
sys.dont_write_bytecode = True
sys.path.insert(0, art_dir)
from PIL import Image, ImageDraw, ImageFilter        # noqa: E402
import tablets_mock as T                             # noqa: E402
import number_model as N                             # noqa: E402

W, H = N.W, N.H                         # 3 : 4, twice what the mock-up had to the centimetre
# file name: (the name on the card, the item's numbers in the game: tablets.txt names the card by them; () = no weapon)
# The throwables (2026-12-25): the game's own names for them; each has its story number first, then the Mercenaries' and later modes' twins.
# An item's number is the game's name hash (murmur3 of the name, "ri3051") [verified-numerically, n=5].
CARDS = {
    "lemi": ("LEMI", (97158149,)), "m1911": ("M1911", (2735256250,)), "v61": ("V61 Custom", (1157345091,)), "usmai": ("USM-AI", (3132227914,)),
    "stake": ("S.T.A.K.E.", (3875003266,)), "samurai": ("Samurai Edge", (949611560,)), "f2": ("F2 Rifle", (4186049118,)), "wcx": ("WCX", (3003110346,)),
    "dragoon": ("Dragoon", (2146816802,)), "syg12": ("SYG-12", (241847407,)), "w870": ("W870 TAC", (738899953,)), "m1897": ("M1897", (2838037082,)),
    "gm79": ("GM 79", (2576167331,)), "wolfsbane": ("M1851 Wolfsbane", (331140406,)), "handcannon": ("Handcannon PZ", (634755339,)),
    "knife": ("Knife", (2292458104,)), "empty": ("Empty", ()),
    # new ones go at the END: a card's place in this list is its paper's pattern
    "pipebomb": ("Pipe Bomb", (1042576120, 3652020516, 2385340303)), "mine": ("Mine", (3213662355, 4246276207)),
    "flash": ("Flash Grenade", (1131327709, 1839283402)), "grenade": ("Hand Grenade", (1617108900, 1535584369)),
    "med": ("First Aid Med", (1429493426, 1213926402)), "injector": ("Med Injector", (941205456, 1656426112)),
}
NO_LINE = ("knife", "empty")            # these carry no rounds: no patch, the name stands where it did


def strip(card):
    """the patch the numbers stand on: exactly their own background colour, running out softly into the paper"""
    x0, y0, x1, y1 = N.STRIP; m = Image.new("L", card.size, 0); ImageDraw.Draw(m).rectangle((x0 - 16, y0 - 7, x1 + 16, y1 + 7), fill=255)
    soft = m.filter(ImageFilter.GaussianBlur(9)); ImageDraw.Draw(soft).rectangle(N.STRIP, fill=255)
    card.paste(Image.new("RGB", card.size, N.FLAT), (0, 0), soft)


if out == "--lines":                    # the lines tablets.txt needs, one per weapon
    print("\n".join("card%d %s" % (n, key) for key, (_, ns) in CARDS.items() for n in ns)); sys.exit(0)
assert N.FLAT == T.LIT and N.INK == T.INK, "the digits' colours are not the cards'"
os.makedirs(out, exist_ok=True)
for i, (key, (name, _)) in enumerate(CARDS.items()):
    line = key not in NO_LINE
    card = T.paper((W, H), T.LIT, 10 + i)
    if line: strip(card)
    d = ImageDraw.Draw(card)
    T.frame(d, (8, 8, W - 9, H - 9), T.GOLD, 2)
    src = os.path.join(art_dir, "cards", key + ".png")
    low = 325 if line else 300
    if os.path.exists(src):
        a = T.art(src, (W - 150, H - low)); card.paste(Image.new("RGB", a.size, T.INK), ((W - a.width) // 2, 70 + (H - low - a.height) // 2), a)
    size = 80
    while size > 30 and d.textlength(name, font=T.font("georgiai.ttf", size)) > W - 130: size -= 2
    d.text((W / 2, H - (188 if line else 130)), name, font=T.font("georgiai.ttf", size), fill=T.FAINT if key == "empty" else T.INK, anchor="mm")
    card.save(os.path.join(out, "card_%s.png" % key))
sheet = T.paper((T.W, T.H), T.SHEET, 1, 5.0); d = ImageDraw.Draw(sheet)      # the mock-up's own sheet and line
T.frame(d, (18, 18, T.W - 18, T.H - 18), T.GOLD, 2)
d.text((T.W / 2, 78), "What will it be, Ethan?", font=T.font("georgiai.ttf", 50), fill=T.INK, anchor="mm")
sheet.save(os.path.join(out, "card_sheet.png"))
print("wrote", len(CARDS) + 1, "pictures")
