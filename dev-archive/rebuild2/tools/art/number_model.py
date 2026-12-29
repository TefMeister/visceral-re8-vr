"""number_model.py -- RE8-246: the ammo on the weapon cards: the picture of the digits and the ONE model that holds every digit in
every place of the line "10 + 30", each as a mesh part of its own (the game shows and hides parts by number).

  python number_model.py picture <out.png>                            the digits' sheet; then card_files.py makes its .tex and .mdf2:
         python card_files.py --size 512 --out <folder> cardnums=<out.png>
  python number_model.py model <out folder> <native/src/cardnumsmath.h>     cardnums.mesh.2101050001, read back and checked
  python number_model.py look <out.png> <card picture.png> <digits' sheet.png> <cardnumsmath.h> <loaded> <carried> [thrown]

The model lies in the card's own square (the game's plane.mesh: 1 x 1 m, facing +z, the picture upright), so it gets the card's own place,
turn and size and rides along with whatever the card does. Which part is which digit comes from cardnumsmath.h.
The digits stand on a flat patch of the card's own colour (FLAT): the card's material cannot be cut out along a letter (Env_Emissive has
no see-through picture slot; none of its 160 uses in the game has the alpha test on), and a cut-out edge would lose the thin strokes at this
size anyway. The card has the same flat colour where the line stands (card_pictures.py, strip()), so no edge shows.
The writer is RE Mesh Editor's (NSACloud), as for the GM 79's shell; no Blender needed. The digits' face is Georgia Italic, as the names.
"""
import contextlib, io, os, re, sys
from PIL import Image, ImageDraw, ImageFont

W, H = 768, 1024                        # the card's picture (card_pictures.py)
FLAT, INK = (0xF0, 0xE6, 0xCC), (0x30, 0x20, 0x14)      # tablets_mock.py's LIT and INK
SIZE = 66                               # the digits' letter size in the card's picture (the name has 80)
PITCH, TALL = 40, 76                    # a digit's tile
LINE_Y = 922                            # the middle of the tiles; the name stands at H - 188
PLUS_W, GAP = 52, 8                     # the plus sign's tile, and the space between it and the digits
STRIP = (W / 2 - PLUS_W / 2 - GAP - 3 * PITCH - 10, LINE_Y - TALL / 2 - 4, W / 2 + PLUS_W / 2 + GAP + 3 * PITCH + 10, LINE_Y + TALL / 2 + 4)   # the card's flat patch
SHEET, COLS, ROWS = 512, 4, 3           # the sheet: 4 across, 3 down: 0-9, plus, dash
BASE = 0.70                             # the letters' base line, from the tile's top
CHARS = "0123456789+\u2013"


def cell(i): return (i % COLS) * SHEET / COLS, (i // COLS) * SHEET / ROWS, SHEET / COLS, SHEET / ROWS


def area(ch):
    """the part of the sheet that is this character's tile (sheet pixels): as wide and tall as the tile, in the middle of its cell"""
    x, y, w, h = cell(CHARS.index(ch)); tw, th = (PLUS_W if ch == "+" else PITCH), TALL
    k = min((w - 16) / PLUS_W, (h - 16) / TALL)      # one scale for all: the letters keep one size
    return x + (w - tw * k) / 2, y + (h - th * k) / 2, tw * k, th * k, k


def picture(path):
    big = 4; im = Image.new("RGB", (SHEET * big, SHEET * big), FLAT); d = ImageDraw.Draw(im)
    for ch in CHARS:
        x, y, w, h, k = area(ch); f = ImageFont.truetype("C:/Windows/Fonts/georgiai.ttf", int(round(SIZE * k * big)))
        m = Image.new("L", (int(400 * big), int(400 * big)), 0); ImageDraw.Draw(m).text((150 * big, 200 * big), ch, font=f, fill=255, anchor="ls")
        x0, _, x1, _ = m.getbbox(); ink = (x1 - x0) / big                       # the ink stands in the middle of its tile
        if ink > w - 1.5 * k: raise SystemExit("%r is %.1f wide, its tile %.1f: make PITCH bigger" % (ch, ink / k, w / k))
        base = y + h * BASE; d.bitmap((int(round((x + w / 2) * big - (x0 + x1) / 2)), int(round(base * big - 200 * big))), m, fill=INK)
    im.resize((SHEET, SHEET), Image.LANCZOS).save(path); print("wrote", os.path.basename(path))


def numbers(header):
    text = open(header, encoding="utf-8").read()
    return {n: int(re.search(r"constexpr int %s = (\d+);" % n, text).group(1)) for n in
            ("PLACES", "LOADED_FIRST", "CARRIED_FIRST", "PLUS", "LOADED_DASH", "CARRIED_DASH", "ONE_FIRST", "TENS_FIRST", "UNITS_FIRST", "PARTS")}


def tiles(n):
    """part number -> (character, the tile's left edge in the card's picture)"""
    mid = W / 2; left0, right0 = mid - PLUS_W / 2 - GAP - PITCH, mid + PLUS_W / 2 + GAP; out = {n["PLUS"]: ("+", mid - PLUS_W / 2)}
    for i in range(10):
        for p in range(n["PLACES"]):
            out[n["LOADED_FIRST"] + p * 10 + i] = (CHARS[i], left0 - p * PITCH); out[n["CARRIED_FIRST"] + p * 10 + i] = (CHARS[i], right0 + p * PITCH)
        out[n["ONE_FIRST"] + i] = (CHARS[i], mid - PITCH / 2); out[n["TENS_FIRST"] + i] = (CHARS[i], mid - PITCH); out[n["UNITS_FIRST"] + i] = (CHARS[i], mid)
    out[n["LOADED_DASH"]] = (CHARS[11], left0); out[n["CARRIED_DASH"]] = (CHARS[11], right0)
    if sorted(out) != list(range(n["PARTS"])): raise SystemExit("the part numbers in the header have a hole or a double")
    return out


def quad(ch, x):
    """the tile's corners (the model's metres) and their places in the sheet (0..1, up), in plane.mesh's own order of points"""
    ax, ay, aw, ah, _ = area(ch); x0, x1 = x / W - 0.5, (x + (PLUS_W if ch == "+" else PITCH)) / W - 0.5; y1, y0 = 0.5 - (LINE_Y - TALL / 2) / H, 0.5 - (LINE_Y + TALL / 2) / H
    u0, u1, v1, v0 = ax / SHEET, (ax + aw) / SHEET, 1 - ay / SHEET, 1 - (ay + ah) / SHEET
    return [[x1, y1, 0.0], [x0, y0, 0.0], [x1, y0, 0.0], [x0, y1, 0.0]], [[u1, v1], [u0, v0], [u1, v0], [u0, v1]]


def writer():
    sys.path.insert(0, os.path.join(os.environ["APPDATA"], "Blender Foundation", "Blender", "5.3", "scripts", "addons", "RE-Mesh-Editor"))
    from modules.mesh import file_re_mesh as F, re_mesh_parse as P
    return F, P


def build(F, P, parts, path):
    """parts: number -> (points, picture places[, triangles]); every one a mesh part with that number, all of one material, flat, facing +z"""
    m = P.ParsedREMesh(); m.materialNameList = ["lambert1"]; m.nameList = ["lambert1"]
    m.bufferHasPosition = m.bufferHasNorTan = m.bufferHasUV = True
    lod = P.LODLevel(); lod.lodDistance = 500.0; every = []                     # plane.mesh's own distance
    for num in sorted(parts):
        pts, uvs = parts[num][:2]; every += pts
        g = P.VisconGroup(); g.visconGroupNum = num; s = P.SubMesh(); s.materialIndex = 0
        s.vertexPosList = pts; s.uvList = uvs; s.uv2List = None; s.colorList = None; s.faceList = parts[num][2] if len(parts[num]) > 2 else [[0, 1, 2], [0, 3, 1]]
        s.normalList = [[0.0, 0.0, 1.0]] * len(pts); s.tangentList = [[127, 0, 0, 127]] * len(pts)          # (the writer takes these as bytes)
        g.subMeshList.append(s); lod.visconGroupList.append(g)
    m.mainMeshLODList = [lod]
    lo = [min(p[i] for p in every) for i in range(3)]; hi = [max(p[i] for p in every) for i in range(3)]; c = [(a + b) / 2 for a, b in zip(lo, hi)]
    for v, k in ((m.boundingBox.min, lo), (m.boundingBox.max, hi)): v.x, v.y, v.z, v.w = k[0], k[1], k[2], 1.0
    b = m.boundingSphere; b.x, b.y, b.z = c; b.r = max(sum((p[i] - c[i]) ** 2 for i in range(3)) ** 0.5 for p in every)
    with contextlib.redirect_stdout(io.StringIO()): F.writeREMesh(F.ParsedREMeshToREMesh(m, 2101050001), path)


def read(F, P, path):
    with contextlib.redirect_stdout(io.StringIO()): m = P.ParsedREMesh(); m.ParseREMesh(F.readREMesh(path))
    return m


def model(out, header):
    F, P = writer(); n = numbers(header); want = {k: quad(*v) for k, v in tiles(n).items()}; path = os.path.join(out, "cardnums.mesh.2101050001"); build(F, P, want, path)
    m = read(F, P, path); got = m.mainMeshLODList[0].visconGroupList; worst = worst_uv = 0.0
    if [g.visconGroupNum for g in got] != sorted(want) or list(m.materialNameList) != ["lambert1"]: raise SystemExit("BAD: the parts or the material read back wrong")
    for g in got:
        s = g.subMeshList[0]; pts, uvs = want[g.visconGroupNum]
        worst = max([worst] + [abs(a - b) for p, q in zip(s.vertexPosList, pts) for a, b in zip(p, q)]); worst_uv = max([worst_uv] + [abs(a - b) for p, q in zip(s.uvList, uvs) for a, b in zip(p, q)])
        if [list(map(int, f)) for f in s.faceList] != [[0, 1, 2], [0, 3, 1]] or any(abs(a - b) > 0.01 for v in s.normalList for a, b in zip(v, (0, 0, 1))): raise SystemExit("BAD: part %d reads back turned" % g.visconGroupNum)
    ok = worst < 1e-6 and worst_uv * SHEET < 0.3
    print("%s cardnums.mesh: %d parts, %d B; points off by %.7f m at most, picture places by %.2f of a sheet pixel" % ("OK  " if ok else "BAD ", len(got), os.path.getsize(path), worst, worst_uv * SHEET))
    if not ok: sys.exit(1)


def look(out, card, sheet, header, loaded, carried, thrown):
    """the card with the line put together from the tiles, as the model puts them"""
    n = numbers(header); t = tiles(n); im = Image.open(card).convert("RGB"); sh = Image.open(sheet).convert("RGB"); on = []
    a, b = str(loaded), str(carried)
    if thrown: on = [n["ONE_FIRST"] + int(b)] if len(b) == 1 else [n["TENS_FIRST"] + int(b[0]), n["UNITS_FIRST"] + int(b[1])]
    else: on = [n["PLUS"]] + [n["LOADED_FIRST"] + (len(a) - 1 - i) * 10 + int(c) for i, c in enumerate(a)] + [n["CARRIED_FIRST"] + i * 10 + int(c) for i, c in enumerate(b)]
    for p in on:
        ch, x = t[p]; ax, ay, aw, ah, _ = area(ch); w = PLUS_W if ch == "+" else PITCH
        im.paste(sh.resize((w, TALL), Image.LANCZOS, box=(ax, ay, ax + aw, ay + ah)), (int(round(x)), int(round(LINE_Y - TALL / 2))))
    im.save(out); print("wrote", os.path.basename(out))


if __name__ == "__main__":
    a = sys.argv[1:]
    if a[:1] == ["picture"]: picture(a[1])
    elif a[:1] == ["model"]: model(a[1], a[2])
    elif a[:1] == ["look"]: look(a[1], a[2], a[3], a[4], int(a[5]), int(a[6]), a[7:] == ["thrown"])
    else: print(__doc__)
