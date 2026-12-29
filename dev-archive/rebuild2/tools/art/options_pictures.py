"""options_pictures.py -- RE8-234 / RE8-360: THE VR OPTIONS SCREEN'S LOOK, from pictures anyone can paint on to the files the game loads.

  python options_pictures.py                 make everything (about half a minute); the game must be started again to see it
  python options_pictures.py install         ... and put the five files into the game folder ("New look for the options screen.cmd" does this; not while
                                            the game runs; only once the screen itself is installed)
  python options_pictures.py check           are the made files the ones this table, these pictures and this look.txt give? (build.sh asks)

TEFA'S PICTURES (2026-12-29: "make it so that the design itself can be changed ... i wanna mess around with it a little more to add more little
details and engravings"): the folder options_skin beside this file. This script NEVER writes over one of them; one that is missing is made in the
first look, so deleting a picture brings that one back.
    sheet.png                      the whole background, 2000 x 1240
    entry.png, entry_lit.png       a line of the list on the left, and the chosen one
    row.png, row_lit.png           a setting's strip on the right, and the chosen one
    knob.png                       the slider's knob; its see-through corners are cut away (any shape without a hole or a notch from the side)
    bar.png, mark.png              the slider's filled part (stretched: one even colour is best) and the line under the chosen Off / On
    look.txt                       the lettering: its colours and its font
    guide.png                      MADE NEW EVERY TIME, not a picture to paint: the sheet with boxes where plates and words land
A picture of another size is fitted to its place (and said).
WHAT IS MADE, in ../../models/options (files.txt puts them into the game folder):
    options_sheet.tex.30 / .mdf2.19      the background with the title and the line of help on it, on the game's own flat square
    options.tex.30 / .mdf2.19            all plates on one picture;  options.mesh.2101050001: every plate a part of its own (optionslist.h numbers them)
    made_from.txt                        what they were made from
    preview_<page>.jpg                   the screen put together from the MADE files, as options.cpp puts it: look at these before starting the game
The table (what settings there are, where everything stands) is native/src/optionslist.h, read as text.
"""
import hashlib, os, re, subprocess, sys, tempfile
sys.dont_write_bytecode = True
from PIL import Image, ImageDraw, ImageFilter, ImageFont
import numpy as np
from tablets_mock import CARD, LIT, INK, FAINT, GOLD, SHEET, frame, paper

HERE = os.path.dirname(os.path.abspath(__file__)); SKIN = os.path.join(HERE, "options_skin"); ROOT = os.path.normpath(os.path.join(HERE, "..", ".."))
OUT = os.path.join(ROOT, "models", "options"); TABLE = os.path.join(ROOT, "native", "src", "optionslist.h")
MADE = ["options_sheet.tex.30", "options_sheet.mdf2.19", "options.tex.30", "options.mdf2.19", "options.mesh.2101050001"]
ATLAS, EDGE = 2048, 6                        # the plates' picture, and the room round each plate on it (its own edge colour runs on there: no seam in the small sizes)
GLOW = 60.0                                  # look.txt's "glow" when it names none. Seen live 2026-12-29 in the dim church room at the held brightness (EV 6.4): 1 dark grey, 8 grey, 30 dull, 80 the approved picture's own colours, 200 burnt out
TITLE, HELP = "VR options", "left stick: the list      right stick  up / down: the setting   left / right: change it      A: on / off      B: back"


def table():
    text = open(TABLE, encoding="utf-8").read()
    n = {k: int(v) for k, v in re.findall(r"^constexpr int ([A-Z0-9_]+) = (\d+);", text, re.M)}
    body = lambda name: text.split("constexpr %s[] = {" % name, 1)[1].split("\n};", 1)[0]           # noqa: E731
    pages = re.findall(r'^\s*\{"([^"]+)"\},', body("Page PAGES"), re.M)
    num = r"(-?[\d.]+)f?"
    rows = [dict(page=int(p), kind=k, first=float(a), last=float(b), steps=int(s), none=float(d), label=l, note=w) for p, k, a, b, s, d, l, w in
            re.findall(r'^\s*\{(\d+), Kind::(\w+), File::\w+, "[^"]*", %s, %s, (\d+), %s, "([^"]*)", "([^"]*)"\},' % (num, num, num), body("Row ROWS"), re.M)]
    if len(pages) != body("Page PAGES").count("{") or len(rows) != body("Row ROWS").count("{"): raise SystemExit("optionslist.h has a line this script cannot read (one entry to a line, the fields in order)")
    return n, pages, rows


# ---- the look -----------------------------------------------------------------------------------------------------------------------------------
LOOK = """# the lettering of the VR options screen (tools/art/options_pictures.py). Colours as #RRGGBB; the font by its file name in Windows' Fonts folder.
ink %s        # the words
faint %s      # the small words, the scale, the words not chosen
font georgiai.ttf
glow %g            # how strongly the whole screen shines by itself: 8 = grey in a dim room, 60 = the first look, 200 = burnt out
""" % ("#%02X%02X%02X" % INK, "#%02X%02X%02X" % FAINT, GLOW)


def look():
    p = os.path.join(SKIN, "look.txt")
    if not os.path.exists(p): os.makedirs(SKIN, exist_ok=True); open(p, "w", encoding="utf-8").write(LOOK)
    got = dict(re.findall(r"^\s*(\w+)\s+(\S+)", open(p, encoding="utf-8-sig").read(), re.M)); out = {}
    for k, d in (("ink", INK), ("faint", FAINT)):
        v = got.get(k, ""); ok = re.fullmatch(r"#[0-9a-fA-F]{6}", v)
        if not ok: print("look.txt: '%s' is not a colour like #302014: the first look's is used" % (k + " " + v))
        out[k] = tuple(int(v[i:i + 2], 16) for i in (1, 3, 5)) if ok else d
    try: out["glow"] = min(100.0, max(0.1, float(got.get("glow", GLOW))))
    except ValueError: print("look.txt: 'glow %s' is not a number: %g is used" % (got["glow"], GLOW)); out["glow"] = GLOW
    out["font"] = got.get("font", "georgiai.ttf")
    try: font(out, 20)
    except OSError: print("look.txt: there is no font %s: Georgia Italic is used" % out["font"]); out["font"] = "georgiai.ttf"
    return out


def font(style, size): return ImageFont.truetype(os.path.join(os.environ.get("WINDIR", "C:/Windows"), "Fonts", style["font"]), size)


def first_sheet(n):
    im = paper((n["SHEET_W"], n["SHEET_H"]), SHEET, 1, 5.0); d = ImageDraw.Draw(im); w, h = im.size; frame(d, (18, 18, w - 18, h - 18), GOLD, 2)
    x = n["LIST_X"] + n["LIST_W"] + 30; d.line((x, 150, x, h - 120), fill=GOLD, width=3); d.line((60, 150, w - 60, 150), fill=GOLD, width=3); return im


def plate(w, h, colour, seed, thick):
    im = paper((w, h), colour, seed, 5.0); ImageDraw.Draw(im).rectangle((3, 3, w - 4, h - 4), outline=GOLD, width=thick); return im


def first_knob(w, h):
    im = Image.new("RGBA", (w, h), (0, 0, 0, 0)); ImageDraw.Draw(im).polygon([(w // 2, 1), (w - 1, h // 2), (w // 2, h - 1), (1, h // 2)], fill=GOLD, outline=INK); return im


def first_mark(w, h): im = Image.new("RGB", (w, h), GOLD); ImageDraw.Draw(im).rectangle((0, 0, w - 1, h - 1), outline=INK); return im


def skin(n):
    """name -> picture, as they lie in the folder; a missing one is made and put there"""
    bar = n["SCALE_X1"] - n["SCALE_X0"]
    first = {"sheet": (n["SHEET_W"], n["SHEET_H"], lambda w, h: first_sheet(n)),
             "entry": (n["LIST_W"], n["ENTRY_H"], lambda w, h: plate(w, h, CARD, 40, 2)), "entry_lit": (n["LIST_W"], n["ENTRY_H"], lambda w, h: plate(w, h, LIT, 41, 5)),
             "row": (n["ROW_W"], n["ROW_H"], lambda w, h: plate(w, h, CARD, 60, 3)), "row_lit": (n["ROW_W"], n["ROW_H"], lambda w, h: plate(w, h, LIT, 61, 5)),
             "knob": (n["KNOB_W"], n["KNOB_H"], first_knob), "bar": (bar, n["BAR_H"], lambda w, h: Image.new("RGB", (w, h), INK)), "mark": (n["MARK_W"], n["MARK_H"], first_mark)}
    os.makedirs(SKIN, exist_ok=True); out = {}
    for name, (w, h, make) in first.items():
        p = os.path.join(SKIN, name + ".png")
        if not os.path.exists(p): make(w, h).save(p); print("made the first look's %s.png" % name)
        im = Image.open(p).convert("RGBA")
        if im.size != (w, h): print("%s.png is %d x %d, its place is %d x %d: fitted" % ((name,) + im.size + (w, h))); im = im.resize((w, h), Image.LANCZOS)
        out[name] = im if name == "knob" else flat(im, name)
    return out


def flat(im, name):
    if im.getextrema()[3][0] < 255:
        print("%s.png has see-through places; the game cannot show those here: the card's colour stands behind them" % name)
        im = Image.alpha_composite(Image.new("RGBA", im.size, CARD + (255,)), im)
    return im.convert("RGB")


# ---- the words on the pictures --------------------------------------------------------------------------------------------------------------------
def fitted(d, text, style, size, room):
    while size > 14 and d.textlength(text, font=font(style, size)) > room: size -= 1
    return font(style, size)


def entry(n, look_, base, name, lit, boxes=None):
    im = base.copy(); d = ImageDraw.Draw(im); f = fitted(d, name, look_, 42, n["LIST_W"] - 72); at = (36, n["ENTRY_H"] / 2 - 2)
    d.text(at, name, font=f, fill=look_["ink"] if lit else look_["faint"], anchor="lm")
    if boxes is not None: boxes.append(d.textbbox(at, name, font=f, anchor="lm"))
    return im


def strip(n, look_, base, row, chosen=0, boxes=None):
    im = base.copy(); d = ImageDraw.Draw(im); y = n["ROW_H"] // 2; x0, x1 = n["SCALE_X0"], n["SCALE_X1"]; ink, faint = look_["ink"], look_["faint"]; room = x0 - 40 - 60
    def words(at, text, f, fill, anchor):                                                          # noqa: E306
        d.text(at, text, font=f, fill=fill, anchor=anchor)
        if boxes is not None: boxes.append(d.textbbox(at, text, font=f, anchor=anchor))
    words((40, y - 17), row["label"], fitted(d, row["label"], look_, 42, room), ink, "lm")
    words((42, y + 30), row["note"], fitted(d, row["note"], look_, 31, room), faint, "lm")
    if row["kind"] == "SLIDER":
        d.line((x0, y, x1, y), fill=faint, width=4)
        for i in range(row["steps"] + 1):
            x = x0 + (x1 - x0) * i / row["steps"]; big = i % 5 == 0 or i == row["steps"]; d.line((x, y - (16 if big else 9), x, y + (16 if big else 9)), fill=faint, width=3)
        words((x0 - 24, y), "0" if row["first"] == 0 else "\u2013", font(look_, 30), faint, "rm"); words((x1 + 24, y), "+", font(look_, 34), faint, "lm")
    else:
        for i, word in enumerate(("Off", "On")): words((n["WORD_X"] + i * n["WORD_STEP"], y - 4), word, font(look_, 42), ink if i == chosen else faint, "mm")
    return im


def sheet_words(look_, im, boxes=None):
    im = im.copy(); d = ImageDraw.Draw(im); w, h = im.size
    for at, text, f, fill in (((w / 2, 86), TITLE, font(look_, 62), look_["ink"]), ((w / 2, h - 62), HELP, fitted(d, HELP, look_, 35, w - 160), look_["faint"])):
        d.text(at, text, font=f, fill=fill, anchor="mm")
        if boxes is not None: boxes.append(d.textbbox(at, text, font=f, anchor="mm"))
    return im


# ---- all plates on one picture, and the model that shows them ---------------------------------------------------------------------------------------
def part_row(pages, rows, i, lit=0, place=0):
    """optionslist.h's part_row(); i = len(rows): the first part after the strips, the knob"""
    return len(pages) * 2 + sum(4 if r["kind"] == "ONOFF" else 2 for r in rows[:i]) + (2 if i < len(rows) and rows[i]["kind"] == "ONOFF" and place else 0) + lit


def plates(n, pages, rows, s, look_):
    """part number (optionslist.h: part_entry, part_row, PART_KNOB ...) -> its picture"""
    out = {}
    for i, name in enumerate(pages):
        for lit in (0, 1): out[i * 2 + lit] = entry(n, look_, s["entry_lit" if lit else "entry"], name, lit)
    for i, row in enumerate(rows):
        for place in (0, 1) if row["kind"] == "ONOFF" else (0,):
            for lit in (0, 1): out[part_row(pages, rows, i, lit, place)] = strip(n, look_, s["row_lit" if lit else "row"], row, place)
    first = part_row(pages, rows, len(rows)); knob = s["knob"]
    solid = np.asarray(knob)[..., 3] >= 128
    if not solid.any(): raise SystemExit("knob.png is see-through everywhere")
    rgb = np.asarray(knob.convert("RGB")).copy()                                       # the knob's colour runs on past its edge, row by row: no dark rim where it is cut
    for y in range(knob.height):
        xs = np.flatnonzero(solid[y])
        if len(xs): rgb[y, :xs[0]] = rgb[y, xs[0]]; rgb[y, xs[-1]:] = rgb[y, xs[-1]]
        else: rgb[y] = GOLD
    full = Image.fromarray(rgb)
    out[first], out[first + 1], out[first + 2] = full, s["bar"], s["mark"]
    return out, first


def pack(pics):
    """the biggest scale at which every plate fits on the one picture, and where each lies: columns as wide as the widest left, filled from the top"""
    order = sorted(pics, key=lambda k: (-pics[k].width, -pics[k].height, k))
    for percent in range(100, 24, -1):
        k = percent / 100; at = {}; x = 0; y = 0; wide = 0; ok = True
        for p in order:
            w, h = int(np.ceil(pics[p].width * k)) + 2 * EDGE, int(np.ceil(pics[p].height * k)) + 2 * EDGE
            if y + h > ATLAS: x += wide; y = 0; wide = 0
            if x + w > ATLAS or h > ATLAS: ok = False; break
            at[p] = (x + EDGE, y + EDGE, w - 2 * EDGE, h - 2 * EDGE); y += h; wide = max(wide, w)
        if ok: return k, at
    raise SystemExit("the plates do not fit on one picture any more: a second one is needed")


def lay(pics, at):
    im = Image.new("RGB", (ATLAS, ATLAS), CARD)
    for p, (x, y, w, h) in at.items():
        small = pics[p].resize((w, h), Image.LANCZOS)
        im.paste(Image.fromarray(np.pad(np.asarray(small), ((EDGE, EDGE), (EDGE, EDGE), (0, 0)), mode="edge")), (x - EDGE, y - EDGE))
    return im


def outline(knob):
    """the knob cut to its shape: bands of 2 points, each from its leftmost to its rightmost solid point; (y, left, right) from the picture's top left"""
    solid = np.asarray(knob)[..., 3] >= 128; h, w = solid.shape; out = []
    for y in range(0, h + 1, 2):
        near = [np.flatnonzero(solid[r]) for r in (y - 1, y) if 0 <= r < h]; xs = [v for v in near if len(v)]
        if xs: out.append((y, float(np.mean([v[0] for v in xs])), float(np.mean([v[-1] + 1 for v in xs]))))
    return out


def shapes(pics, at, knob, first):
    """part number -> (points in metres, 1 mm to a picture point, facing +z; their places on the picture; the triangles), in plane.mesh's order of points"""
    out = {}
    for p, im in pics.items():
        ax, ay, aw, ah = at[p]; w, h = im.size; left = 0.0 if p == first + 1 else -w / 2             # the bar begins at the middle
        uv = lambda x, y: [(ax + aw * x / w) / ATLAS, 1 - (ay + ah * y / h) / ATLAS]                 # noqa: E731
        pt = lambda x, y: [(left + x) / 1000, (h / 2 - y) / 1000, 0.0]                               # noqa: E731
        if p == first:
            lines = outline(knob); pts, uvs, tri = [], [], []
            for y, a, b in lines: pts += [pt(a, y), pt(b, y)]; uvs += [uv(a, y), uv(b, y)]
            for i in range(len(lines) - 1): k = i * 2; tri += [[k + 1, k + 2, k + 3], [k + 1, k, k + 2]]
        else:
            pts, uvs, tri = [pt(w, 0), pt(0, h), pt(w, h), pt(0, 0)], [uv(w, 0), uv(0, h), uv(w, h), uv(0, 0)], [[0, 1, 2], [0, 3, 1]]
        out[p] = (pts, uvs, tri)
    return out


def write_model(parts, path):
    import number_model as N
    F, P = N.writer(); N.build(F, P, parts, path); m = N.read(F, P, path); got = m.mainMeshLODList[0].visconGroupList; worst = worst_uv = 0.0
    if [g.visconGroupNum for g in got] != sorted(parts) or list(m.materialNameList) != ["lambert1"]: raise SystemExit("BAD: the parts or the material read back wrong")
    for g in got:
        s = g.subMeshList[0]; pts, uvs, tri = parts[g.visconGroupNum]
        if len(s.vertexPosList) != len(pts) or [list(map(int, f)) for f in s.faceList] != tri: raise SystemExit("BAD: part %d reads back another shape" % g.visconGroupNum)
        worst = max([worst] + [abs(a - b) for p, q in zip(s.vertexPosList, pts) for a, b in zip(p, q)]); worst_uv = max([worst_uv] + [abs(a - b) for p, q in zip(s.uvList, uvs) for a, b in zip(p, q)])
    if worst > 1e-6 or worst_uv * ATLAS > 1.1: raise SystemExit("BAD: the model reads back %.7f m off, its picture places %.2f points" % (worst, worst_uv * ATLAS))
    print("OK   options.mesh: %d parts, %d B, read back: points off by %.7f m at most, picture places by %.2f points" % (len(got), os.path.getsize(path), worst, worst_uv * ATLAS))
    return {g.visconGroupNum: ([list(map(float, v)) for v in g.subMeshList[0].vertexPosList], [list(map(float, v)) for v in g.subMeshList[0].uvList], [list(map(int, f)) for f in g.subMeshList[0].faceList]) for g in got}


# ---- the screen put together again, the way options.cpp does it ---------------------------------------------------------------------------------------
def preview(n, pages, rows, sheet, atlas, model, page, lit, path):
    im = sheet.copy(); first = part_row(pages, rows, len(rows))
    def part(p, x, y, sx=1.0, s=1.0, shadow=0):                                                    # noqa: E306
        pts, uvs, tri = model[p]; px = [(x + a * 1000 * s * sx, y - b * 1000 * s) for a, b, _ in pts]; uv = [(u * ATLAS, (1 - v) * ATLAS) for u, v in uvs]
        x0, y0, x1, y1 = (int(np.floor(min(a for a, _ in px))), int(np.floor(min(b for _, b in px))), int(np.ceil(max(a for a, _ in px))), int(np.ceil(max(b for _, b in px))))
        if x1 <= x0 or y1 <= y0: return
        box = (min(u for u, _ in uv), min(v for _, v in uv), max(u for u, _ in uv), max(v for _, v in uv)); pic = atlas.resize((x1 - x0, y1 - y0), Image.LANCZOS, box=box)
        big = 4; m = Image.new("L", ((x1 - x0) * big, (y1 - y0) * big), 0); d = ImageDraw.Draw(m)
        for t in tri: d.polygon([((px[i][0] - x0) * big, (px[i][1] - y0) * big) for i in t], fill=255)
        im.paste(pic, (x0, y0), m.resize(pic.size, Image.LANCZOS))
    spot = lambda x, y, w, h, gap, i: (x + w / 2, n["TOP"] + i * (h + gap) + h / 2)                 # noqa: E731
    for i in range(len(pages)): part(i * 2 + (i == page), *spot(n["LIST_X"], 0, n["LIST_W"], n["ENTRY_H"], n["ENTRY_GAP"], i), s=1.02 if i == page else 1.0)
    for k, (r, row) in enumerate([(r, row) for r, row in enumerate(rows) if row["page"] == page]):
        x, y = spot(n["ROW_X"], 0, n["ROW_W"], n["ROW_H"], n["ROW_GAP"], k); s = 1.02 if k == lit else 1.0; part(part_row(pages, rows, r, int(k == lit), int(row["none"]) if row["kind"] == "ONOFF" else 0), x, y, s=s)
        full = (row["none"] - row["first"]) / (row["last"] - row["first"]); left = x - n["ROW_W"] / 2 * s
        if row["kind"] == "SLIDER":
            part(first + 1, left + n["SCALE_X0"] * s, y, sx=full, s=s); part(first, left + (n["SCALE_X0"] + (n["SCALE_X1"] - n["SCALE_X0"]) * full) * s, y, s=s)
        else: part(first + 2, left + (n["WORD_X"] + n["WORD_STEP"] * row["none"]) * s, y + n["MARK_Y"] * s, s=s)
    im.save(path, quality=88)


def guide(n, pages, rows, s, look_, path):
    """where plates cover the sheet (grey) and where words and scales stand (red): paint what matters elsewhere"""
    boxes = []; im = sheet_words(look_, s["sheet"], boxes).convert("RGBA"); over = Image.new("RGBA", im.size, (0, 0, 0, 0)); d = ImageDraw.Draw(over); f = font(look_, 26)
    for i in range(n["SHEET_H"]):
        y = n["TOP"] + i * (n["ENTRY_H"] + n["ENTRY_GAP"])
        if i >= 8: break
        d.rectangle((n["LIST_X"], y, n["LIST_X"] + n["LIST_W"], y + n["ENTRY_H"]), fill=(60, 60, 60, 70 if i < len(pages) else 25), outline=(60, 60, 60, 200)); d.text((n["LIST_X"] + n["LIST_W"] - 12, y + 8), "entry.png" if i < len(pages) else "room for more", font=f, fill=(20, 20, 20, 255), anchor="ra")
    most = max(sum(r["page"] == p for r in rows) for p in range(len(pages)))
    for i in range(7):
        y = n["TOP"] + i * (n["ROW_H"] + n["ROW_GAP"]); x = n["ROW_X"]
        d.rectangle((x, y, x + n["ROW_W"], y + n["ROW_H"]), fill=(60, 60, 60, 70 if i < most else 25), outline=(60, 60, 60, 200)); d.text((x + n["ROW_W"] - 12, y + 8), "row.png" if i < most else "room for more", font=f, fill=(20, 20, 20, 255), anchor="ra")
    on = [r for r in rows if r["page"] == 0]
    for i, r in enumerate(on):
        b = []; strip(n, look_, s["row"], r, 0, b)
        if r["kind"] == "SLIDER": b.append((n["SCALE_X0"] - n["KNOB_W"] / 2, n["ROW_H"] / 2 - n["KNOB_H"] / 2, n["SCALE_X1"] + n["KNOB_W"] / 2, n["ROW_H"] / 2 + n["KNOB_H"] / 2))
        boxes += [(n["ROW_X"] + x0, n["TOP"] + i * (n["ROW_H"] + n["ROW_GAP"]) + y0, n["ROW_X"] + x1, n["TOP"] + i * (n["ROW_H"] + n["ROW_GAP"]) + y1) for x0, y0, x1, y1 in b]
    for i, name in enumerate(pages):
        b = []; entry(n, look_, s["entry"], name, 0, b); y = n["TOP"] + i * (n["ENTRY_H"] + n["ENTRY_GAP"]); boxes += [(n["LIST_X"] + x0, y + y0, n["LIST_X"] + x1, y + y1) for x0, y0, x1, y1 in b]
    for b in boxes: d.rectangle(b, outline=(200, 0, 0, 255), width=3)
    Image.alpha_composite(im, over).convert("RGB").save(path)


# ---- what the made files were made from ------------------------------------------------------------------------------------------------------------------
def source_of(n, pages, rows):
    """everything that shows on the pictures; a value's default and where it is kept do not (they change nothing here)"""
    h = hashlib.sha256(repr((n, pages, [(r["page"], r["kind"], r["first"] == 0, r["steps"], r["label"], r["note"]) for r in rows], TITLE, HELP, GLOW)).encode())
    code = open(os.path.abspath(__file__), encoding="utf-8").read().replace("\r\n", "\n"); h.update(code.encode())
    for name in sorted(os.listdir(SKIN)) if os.path.isdir(SKIN) else []:
        if name == "look.txt": h.update(open(os.path.join(SKIN, name), encoding="utf-8").read().encode())
        elif name.endswith(".png") and name != "guide.png": im = Image.open(os.path.join(SKIN, name)).convert("RGBA"); h.update(name.encode() + repr(im.size).encode() + im.tobytes())
    return h.hexdigest()


def check():
    n, pages, rows = table(); p = os.path.join(OUT, "made_from.txt"); gone = [f for f in MADE if not os.path.exists(os.path.join(OUT, f))]
    if gone or not os.path.exists(p) or open(p).read().strip() != source_of(n, pages, rows):
        print("options screen: its pictures are older than its table or its skin%s: run  python tools/art/options_pictures.py" % (" (missing: %s)" % ", ".join(gone) if gone else "")); return 1
    print("options screen: %d settings on %d pages, the pictures are of this table and this skin" % (len(rows), len(pages))); return 0


def make():
    n, pages, rows = table(); s = skin(n); look_ = look(); os.makedirs(OUT, exist_ok=True)
    pics, first = plates(n, pages, rows, s, look_); k, at = pack(pics); atlas = lay(pics, at); sheet = sheet_words(look_, s["sheet"])
    print("%d settings on %d pages: %d plates on one %d x %d picture at %d %% of their size" % (len(rows), len(pages), len(pics), ATLAS, ATLAS, round(k * 100)))
    with tempfile.TemporaryDirectory() as work:
        for name, im in (("options", atlas), ("options_sheet", sheet)): im.save(os.path.join(work, name + ".png"))
        files = os.path.join(work, "files")
        run = subprocess.run([sys.executable, os.path.join(HERE, "card_files.py"), "--out", files, "--size", str(ATLAS), "--glow", str(look_["glow"])] + ["%s=%s" % (x, os.path.join(work, x + ".png")) for x in ("options", "options_sheet")], capture_output=True, text=True)
        print(run.stdout.strip())
        if run.returncode != 0: raise SystemExit("the game's picture files were not made:\n" + run.stderr[-1500:])
        model = write_model(shapes(pics, at, s["knob"], first), os.path.join(files, MADE[4]))
        for f in MADE: os.replace(os.path.join(files, f), os.path.join(OUT, f)) if os.path.splitdrive(files)[0] == os.path.splitdrive(OUT)[0] else open(os.path.join(OUT, f), "wb").write(open(os.path.join(files, f), "rb").read())
    for p, name in enumerate(pages): preview(n, pages, rows, sheet, atlas, model, p, 0, os.path.join(OUT, "preview_%d.jpg" % p))
    guide(n, pages, rows, s, look_, os.path.join(SKIN, "guide.png"))
    open(os.path.join(OUT, "made_from.txt"), "w").write(source_of(n, pages, rows) + "\n"); print("done: models/options, options_skin/guide.png")


def install():
    game = os.environ.get("VILLAGE_FOLDER", r"C:\Steam\steamapps\common\Resident Evil Village BIOHAZARD VILLAGE"); there = os.path.join(game, "natives", "stm", "visceral")
    if "re8.exe" in subprocess.run(["tasklist"], capture_output=True, text=True).stdout.lower(): raise SystemExit("NOT PUT IN: Village is running. Close it and start this again.")
    listed = os.path.join(game, "reframework", "data", "visceral_re8", "INSTALLED.txt"); lines = open(listed, encoding="utf-8").read().splitlines() if os.path.exists(listed) else []
    if not any(l.endswith("natives/stm/visceral/options.mesh.2101050001") for l in lines): raise SystemExit("The pictures are made. They are NOT in the game: the options screen itself is not installed there yet.")
    for f in MADE:
        data = open(os.path.join(OUT, f), "rb").read(); open(os.path.join(there, f), "wb").write(data); rel = "natives/stm/visceral/" + f
        lines = [("%s  %s" % (hashlib.sha256(data).hexdigest()[:16], rel)) if l.endswith("  " + rel) else l for l in lines]
    open(listed, "w", encoding="utf-8", newline="\n").write("\n".join(lines) + "\n"); print("The new look is in the game folder: start Village to see it.")


if __name__ == "__main__":
    if sys.argv[1:] == ["install"]: make(); install(); sys.exit(0)
    if sys.argv[1:] == ["check"]: sys.exit(check())
    if sys.argv[1:]: print(__doc__); sys.exit(2)
    make()
