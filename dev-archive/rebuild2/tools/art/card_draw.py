"""card_draw.py -- RE8-246: the ink drawings for the weapon cards, made by the local picture maker (ComfyUI + FLUX schnell; its pictures are free to use).

    python card_draw.py <comfy_gen.py> [name ...] [--seeds 3]     draws each name (all of them without one), each seed its own picture
Pictures land in ComfyUI's own output folder as card_<name>_s<seed>_*.png. The one picked by eye goes to cards/<name>.png (grey, 1344 x 768) with
`--take <picture> <name>`; card_pictures.py then puts it on its card. NEVER while a game runs: the maker needs about 17 GB of memory.
What the game's guns are modelled on: LEMI / M1911 = Colt 1911, V61 = Skorpion vz. 61, USM-AI = HK USP, S.T.A.K.E. = a big modern magnum revolver,
Samurai Edge = Beretta 92, F2 = FR F2, WCX = a short AR rifle, Dragoon = an AK rifle, SYG-12 = Saiga-12, W870 = Remington 870, GM 79 = M79.
"""
import os, subprocess, sys

STYLE = ("antique black ink engraving of one single {0}, exact flat side view, the muzzle points to the right, the whole weapon visible and centred, "
         "thin clean black lines, fine cross-hatching, old weapon catalogue illustration, isolated on a plain pure white background, no shadow, no text")
THING = ("antique black ink engraving of one single {0}, front view, whole object visible and centred, thin clean black lines, fine cross-hatching, "
         "old catalogue illustration, isolated on a plain pure white background, no shadow, no text")
GUNS = {
    "m1911": "Colt M1911 semi-automatic pistol with plain wooden grip",
    "v61": "tiny compact Skorpion machine pistol, a small boxy pistol with a very short thin barrel, a small round pistol grip and a short curved magazine in front of the trigger guard, no stock",
    "usmai": "Heckler and Koch USP semi-automatic pistol",
    "stake": "very large modern double-action magnum revolver with a long heavy barrel with a flat full underlug and a rubber grip",
    "samurai": "Beretta 92FS semi-automatic pistol with an open slide top",
    "f2": "military bolt-action sniper rifle with a telescopic scope, a long barrel, a short box magazine and a folded bipod",
    "wcx": "short modern AR-15 style carbine with a red dot sight, a curved box magazine and an adjustable stock",
    "dragoon": "AK-47 style assault rifle with a curved magazine, wooden stock and wooden handguard",
    "syg12": "Saiga-12 semi-automatic shotgun with a straight box magazine, a pistol grip and a skeleton stock",
    "w870": "modern tactical Remington 870 pump-action shotgun with a pistol grip stock and a ribbed pump",
    "gm79": "M79 grenade launcher, like a short sawed-off single barrel shotgun with one very fat short smooth tube as its barrel, a wooden shoulder stock, a small wooden fore-end and a tall flip-up sight, no magazine",
    "wolfsbane": "Colt 1851 Navy percussion revolver with a long octagonal barrel, a brass trigger guard and a wooden grip",
    "handcannon": "huge ornate double-action revolver with a very long thick barrel, a large cylinder and a curved wooden grip",
}
THINGS = {
    "pipebomb": "home-made pipe bomb, a short iron pipe with a screwed cap at each end, wrapped with wire and tape, with a fuse",
    "mine": "small round flat metal land mine like a thick disc with a round button in the middle of its top, seen a little from above, floating in empty white space",
    "med": "small glass medicine bottle with a cork stopper and a blank paper label, filled with liquid",
    "injector": "medical auto-injector pen with a protective cap",
    "flash": "cylindrical military flashbang grenade with holes in its body, a lever and a pull ring",
    "grenade": "round military hand grenade with a lever and a pull ring",
}


def take(picture, name):
    from PIL import Image
    a = Image.open(picture).convert("L"); out = os.path.join(os.path.dirname(os.path.abspath(__file__)), "cards", name + ".png")
    a.point(lambda v: 255 if v > 238 else v).save(out); print("cards/%s.png %s" % (name, a.size))


def main():
    a = sys.argv[1:]
    if a and a[0] == "--take": return take(a[1], a[2])
    seeds = 3
    if "--seeds" in a: i = a.index("--seeds"); seeds = int(a[i + 1]); del a[i:i + 2]
    if not a: sys.exit(__doc__)
    gen, names = a[0], a[1:] or list(GUNS) + list(THINGS)
    for n in names:
        words = STYLE.format(GUNS[n]) if n in GUNS else THING.format(THINGS[n])
        for s in range(1, seeds + 1):
            r = subprocess.run([sys.executable, gen, words, "card_%s_s%d" % (n, s), str(100 * s + len(n))], capture_output=True, text=True, encoding="utf-8", errors="replace")
            print(n, s, "ok" if r.returncode == 0 else "FAILED", (r.stdout + r.stderr).strip().replace("\n", " | ")[-160:], flush=True)


if __name__ == "__main__": main()
