"""card_files.py -- RE8-246 T3: a picture of our own -> the two files a weapon card needs in Village (.tex.30 + .mdf2.19).

  python card_files.py --template <a one-material Env_Emissive .mdf2.19 of the game> --out <folder> [--glow 1.0]
                       [--material lambert1] [--size 1024] <name>=<picture.png> [<name>=<picture.png> ...]

Writes <out>/<name>.tex.30 and <out>/<name>.mdf2.19. In the game folder they go under natives/stm/visceral/; the code and
tablets.txt call them visceral/<name>.mdf2 (no natives/stm, no version number).
The model is the game's own flat square (vfx/mesh/mesh_primitive/plane.mesh, 1 m, one material named lambert1): a model and
its material file must name the same material, so the material is renamed to that. The picture is squeezed into a square
(power of two, like the game's own); the card's real shape comes back from the size line (x 0.12, y 0.16).
The colour stands in BaseMetalMap (lit by the room) and in EmissiveMap (glows by itself, so it can be read in the dark).
In BaseMetalMap the alpha is not-metal on the game's ALBD pictures and metal on its ALBM ones: Metallic is 0 here, so it does
not matter; the alpha is written full.
The .tex: BC7 sRGB, version 30, the small pictures end at 8 x 8 and the flags are 0x00 / 0x05, as on the game's own pictures
that have no big twin under streaming/ (dish_albd.tex). Bit 0 of the first flag means "there is a twin": never set it here.
For a test: <name>=@<a picture path of the game, no version> writes only the material, pointing at the game's own picture (a control
for "is it our picture that does not load?"); --area u0,v0,u1,v1 puts the picture into that part of the square (the parchment model
shows 0.005,0.006,0.75,1.0 of its picture) and --material names that model's material.
Every file is read back and checked before this says OK. The writer is RE Mesh Editor's (NSACloud; DirectXTex inside).
Nothing of the game's pictures goes into the output; the template gives its settings and the names of two blank pictures.
"""
import argparse, contextlib, ctypes, io, os, struct, sys

ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
ap.add_argument("items", nargs="+", help="<name>=<picture.png>")
ap.add_argument("--template", default=os.path.join(os.path.dirname(os.path.abspath(__file__)), "card_template.mdf2.19"))   # one of our own cards
ap.add_argument("--out", required=True)
ap.add_argument("--glow", type=float, default=1.0, help="EmissiveIntensity (the game's own: 10 to 100; the ghost plate 25)")
ap.add_argument("--material", default="lambert1")
ap.add_argument("--size", type=int, default=1024)
ap.add_argument("--area", default="0,0,1,1", help="the part of the picture the model shows")
ap.add_argument("--remesh-dir", default=os.path.join(os.environ.get("APPDATA", ""), "Blender Foundation", "Blender", "5.3",
                                                     "scripts", "addons", "RE-Mesh-Editor"))
a = ap.parse_args()
sys.path.insert(0, a.remesh_dir)
ctypes.windll.ole32.CoInitializeEx(None, 0)
import numpy as np                                            # noqa: E402
from PIL import Image                                         # noqa: E402
from modules.mdf import file_re_mdf as M                      # noqa: E402
from modules.tex import re_tex_utils as TU                    # noqa: E402
from modules.ddsconv.directx.texconv import Texconv           # noqa: E402

VERSION, BC7_SRGB, HEAD, MIP = 30, 99, 0x28, 0x10
quiet = lambda: contextlib.redirect_stdout(io.StringIO())     # noqa: E731


def dds_payload(png, work):
    with quiet(): TU.ImageListToDDS([(png, "BC7_UNORM_SRGB")], outDir=work, generateMipMaps=True)
    d = open(os.path.join(work, os.path.splitext(os.path.basename(png))[0] + ".dds"), "rb").read()
    if d[84:88] != b"DX10" or struct.unpack_from("<I", d, 128)[0] != BC7_SRGB: raise SystemExit("the converter did not write BC7 sRGB")
    return d[148:]


def write_tex(path, payload, n):
    mips, off, src, table, body = [], 0, 0, b"", b""
    while (n >> len(mips)) >= 8: mips.append(n >> len(mips))
    at = HEAD + MIP * len(mips)
    for m in mips:
        row, size = (m // 4) * 16, (m // 4) ** 2 * 16
        table += struct.pack("<QII", at + off, row, size); body += payload[src:src + size]; off += size; src += size
    if len(body) != off: raise SystemExit("the converter's file is too short")
    head = struct.pack("<4sIHHHBBIiIBBHQ", b"TEX\0", VERSION, n, n, 1, 1, MIP * len(mips), BC7_SRGB, -1, 0, 0, 5, 0, 0)
    assert len(head) == HEAD
    open(path, "wb").write(head + table + body)


os.makedirs(a.out, exist_ok=True)
work = os.path.join(a.out, "_work"); os.makedirs(work, exist_ok=True)
bad = 0
for item in a.items:
    name, pic = item.split("=", 1)
    game = pic[1:] if pic.startswith("@") else None
    path = game or "visceral/%s.tex" % name
    if not game:
        u0, v0, u1, v1 = (int(round(float(v) * a.size)) for v in a.area.split(","))
        im = Image.new("RGB", (a.size, a.size), (0xC6, 0xB6, 0x98)); im.paste(Image.open(pic).convert("RGB").resize((u1 - u0, v1 - v0), Image.LANCZOS), (u0, v0))
        png = os.path.join(work, name + ".png"); im.convert("RGBA").save(png)
        tex = os.path.join(a.out, name + ".tex.30"); write_tex(tex, dds_payload(png, work), a.size)
    with quiet(): mdf = M.readMDF(a.template)
    if len(mdf.materialList) != 1 or not mdf.materialList[0].mmtrPath.endswith("Env_Emissive.mmtr"): raise SystemExit("the template must be a one-material Env_Emissive file")
    m = mdf.materialList[0]; m.materialName = a.material
    for t in m.textureList:
        if t.textureType in ("BaseMetalMap", "EmissiveMap"): t.texturePath = path
        elif t.textureType == "NormalRoughnessMap": t.texturePath = "systems/rendering/NullNormalRoughness.tex"
    want = {"BaseColor": [1, 1, 1, 1], "EmissiveColor": [1, 1, 1, 1], "EmissiveIntensity": [a.glow], "EmissiveRate": [1.0], "Metallic": [0.0], "Roughness": [1.0]}
    for p in m.propertyList:
        if p.propName in want: p.propValue = [float(v) for v in want[p.propName]]
    out = os.path.join(a.out, name + ".mdf2.19")
    with quiet(): M.writeMDF(mdf, out); back = M.readMDF(out).materialList[0]
    # ---- read back
    err = np.zeros(1)
    if not game:
        with quiet(): TU.convertTexFileToDDS(tex, os.path.join(work, name + "_back.dds")); shown = Texconv().convert_to_png(os.path.join(work, name + "_back.dds"), out=work, verbose=False)
        err = np.abs(np.asarray(Image.open(shown).convert("RGB"), dtype=int) - np.asarray(im, dtype=int))
    got = {p.propName: list(p.propValue) for p in back.propertyList}
    ok = back.materialName == a.material and [t.texturePath for t in back.textureList].count(path) == 2 \
        and all(abs(x - y) < 1e-4 for k, v in want.items() for x, y in zip(got[k], v)) and err.mean() < 2.0
    bad += not ok
    print("%s %s: tex %d B, picture off by %.2f of 255 on average (most %d); mdf2 %d B, material '%s', glow %.2f" %
          ("OK  " if ok else "BAD ", name, 0 if game else os.path.getsize(tex), err.mean(), err.max(), os.path.getsize(out), back.materialName, got["EmissiveIntensity"][0]))
sys.exit(1 if bad else 0)
