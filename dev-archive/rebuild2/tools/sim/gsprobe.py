"""gsprobe.py -- RE8-198 (2026-12-19): SAMPLE A GUN'S REAL SURFACE from the game's own picture. The gun's collision shapes are
drawn WITH depth (gunshapes.cpp), so a small ball inside the gun is unseen and shows (cyan) the moment it pokes out of the
metal. For each ray (a start point inside the gun and a way out, in the frame of one of the gun's joints) a 3 mm ball is
pushed out along it, and the first push at which cyan shows in the game window is found by halving; the surface is there.
The camera looks at the ray from the side it points to (gunview.py's views), with Ethan's hands hidden while it works.

    python gsprobe.py run <out.json> [set]     sample a set of rays (default "lemi"), write every surface point
    python gsprobe.py hands on|off             Ethan's two hands drawn or not (probe.py, q_hands_draw.lua)
Needs what gunview.py needs, and probe.py's script in the game. Writes the game's gunshapes.json while it runs (the gun's
own list is put back as it was at the end).
"""
import json, math, os, sys, time
HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
import evp, gunview, probe

DATA = evp.DATA
GS = os.path.join(DATA, "gunshapes.json")
BALL_MM = 3.0
SHOW_PX = 6                    # this many cyan pixels = the ball shows
MAX_MM = 45.0
STEP_MM = 0.5                  # the halving stops here
SETTLE_S = 0.28

def cyan(img):
    import numpy as np
    a = np.asarray(img, dtype=np.int16)
    r, g, b = a[..., 0], a[..., 1], a[..., 2]
    return int(((g - r > 45) & (b - r > 45) & (g > 70) & (b > 70)).sum())

def hands(on):
    lua = open(os.path.join(HERE, "q_hands_draw.lua"), encoding="utf-8").read()
    if not on: lua = lua.replace("true --[[DRAW]]", "false")
    return probe.run(lua).strip()

def write(gun, shapes):
    try: all_ = json.load(open(GS))
    except Exception: all_ = {}
    all_.setdefault("guns", {})[gun] = shapes
    all_["sel"] = -1; all_["show"] = True
    tmp = GS + ".new"; json.dump(all_, open(tmp, "w")); os.replace(tmp, GS)

def ball(on, p_mm):
    return {"name": "probe", "on": on, "x": p_mm[0] / 1000, "y": p_mm[1] / 1000, "z": p_mm[2] / 1000, "len": 0, "r": BALL_MM / 1000, "yaw": 0, "pitch": 0}

def seen(gun, on, p_mm):
    import gameshot
    write(gun, [ball(on, p_mm)])
    time.sleep(SETTLE_S)
    img, _ = gameshot.grab()
    return cyan(img)

# ---- the rays: (name, joint, start mm, way out (unit, that joint's frame), view) ----
def unit(v):
    n = math.sqrt(sum(c * c for c in v)); return [c / n for c in v]

def lemi_rays():
    rays = []
    # the slide and the frame under it: stations along the barrel; start on the bore line (y 52 in the gun = slide y +5)
    for z in range(-25, 141, 15):
        zs = z - 58.6
        for name, d, view in (("slide L", (1, 0, 0), "left"), ("slide R", (-1, 0, 0), "right"), ("slide top", (0, 1, 0), "top"),
                              ("slide TL", (1, 1, 0), "ul"), ("slide TR", (-1, 1, 0), "ur")):
            rays.append(("%s z%d" % (name, z), "Slide", [0, 5.0, zs], unit(d), view))
        for name, d, view in (("frame L", (1, 0, 0), "left"), ("frame R", (-1, 0, 0), "right"), ("frame under", (0, -1, 0), "bottom")):
            rays.append(("%s z%d" % (name, z), "", [0, 32.0, z], unit(d), view))
    for name, d, view in (("slide front", (0, 0, 1), "front"), ("slide back", (0, 0, -1), "back")):
        rays.append((name, "Slide", [0, 5.0, 0.0], unit(d), view))
    # the trigger guard: from the trigger's place downward and forward
    for name, d, view in (("guard down", (0, -1, 0), "bottom"), ("guard front", (0, -0.3, 1), "front"), ("guard L", (1, 0, 0), "left"), ("guard R", (-1, 0, 0), "right")):
        rays.append((name, "", [0, 22.0, 62.0], unit(d), view))
    # the grip, in the magazine's own frame (tilted 18 deg back): stations down its length, start on its middle line
    for y in range(-5, -96, -10):
        for name, d, view in (("grip L", (1, 0, 0), "left"), ("grip R", (-1, 0, 0), "right"), ("grip front", (0, 0, 1), "front"), ("grip back", (0, 0, -1), "back")):
            rays.append(("%s y%d" % (name, y), "Magazine", [0, float(y), 4.0], unit(d), view))
    rays.append(("grip bottom", "Magazine", [0, -60.0, 4.0], [0, -1.0, 0], "bottom"))
    return rays

def m1897_rays():
    # 2026-12-19 (RE8-205): the M1897 where the hands touch it. Gun frame (mm): the barrel's line y 48 (muzzle z 777), the
    # magazine tube under it y ~16, the pump (Reload_Slider, at 0, 16.4, 450.8, rides the pump), the receiver z ~60..260
    # (the shell port: Bullet 0, 15.1, 209.7), the grip / wrist behind the trigger (Trigger 0, -3.6, 53.6)
    rays = []
    for z in range(270, 771, 50):
        for name, d, view in (("barrel L", (1, 0, 0), "left"), ("barrel R", (-1, 0, 0), "right"), ("barrel top", (0, 1, 0), "top")):
            rays.append(("%s z%d" % (name, z), "", [0, 48.0, float(z)], unit(d), view))
    for z in range(270, 701, 30):
        for name, d, view in (("tube L", (1, 0, 0), "left"), ("tube R", (-1, 0, 0), "right"), ("tube under", (0, -1, 0), "bottom")):
            rays.append(("%s z%d" % (name, z), "", [0, 16.0, float(z)], unit(d), view))
    for z in range(60, 271, 25):
        for name, d, view in (("receiver L", (1, 0, 0), "left"), ("receiver R", (-1, 0, 0), "right"), ("receiver top", (0, 1, 0), "top"), ("receiver under", (0, -1, 0), "bottom")):
            rays.append(("%s z%d" % (name, z), "", [0, 30.0, float(z)], unit(d), view))
    for z in range(-60, 41, 20):
        for name, d, view in (("wrist L", (1, 0, 0), "left"), ("wrist R", (-1, 0, 0), "right"), ("wrist under", (0, -1, 0), "bottom"), ("wrist top", (0, 1, 0), "top")):
            rays.append(("%s z%d" % (name, z), "", [0, -5.0, float(z)], unit(d), view))
    return rays

SETS = {"lemi": ("ri3046_Inventory", lemi_rays), "m1897": ("ri3036_Inventory", m1897_rays)}
LOOK_BUCKET_MM = 150.0   # a long gun: the camera looks at each stretch of it in turn (rays grouped by view and stretch)

def run(out_path, set_name):
    gun, maker = SETS[set_name]
    rays = maker()
    only = os.environ.get("ONLY")
    if only: rays = [r for r in rays if any(o in r[0] for o in only.split(","))]
    try: before = json.load(open(GS))
    except Exception: before = None
    m = evp.load(evp.MAP, {})
    if "yaw" not in m: m = evp.room_map()
    print(hands(False))
    results = []
    by_view = {}
    SLIDE_AT, RS_AT = (0.0, 47.4, 58.6), (0.0, 16.4, 450.8)
    def gun_z(r):
        st = r[2]; return st[2] + (SLIDE_AT[2] if r[1] == "Slide" else RS_AT[2] if r[1] == "Reload_Slider" else 0.0)
    long_gun = set_name != "lemi"
    for r in rays:
        b = round(gun_z(r) / LOOK_BUCKET_MM) if long_gun else 0
        by_view.setdefault((r[4], b), []).append(r)
    try:
        for (view, b), group in by_view.items():
            s = evp.fresh_state(0.3)
            g = s["gun_w"]
            p = gunview.gun_point(g, [0, 30, b * LOOK_BUCKET_MM] if long_gun else [0, 30, 50])
            d = gunview.VIEWS[view]; n = math.sqrt(sum(c * c for c in d))
            off = gunview.qrot(g[3:7], [c / n * 0.20 for c in d])
            gunview.look(p, [p[i] + off[i] for i in range(3)], m)
            time.sleep(0.8)
            write(gun, []); time.sleep(SETTLE_S)
            import gameshot
            base = cyan(gameshot.grab()[0])
            for name, on, start, way, _ in group:
                at = lambda t: [start[i] + way[i] * t for i in range(3)]
                c0 = seen(gun, on, at(0.0)) - base
                if c0 > SHOW_PX:
                    results.append({"ray": name, "on": on, "start": start, "way": way, "view": view, "outside": True})
                    print("%-20s %-6s starts OUTSIDE the gun (%d px)" % (name, view, c0)); continue
                lo, hi = 0.0, MAX_MM
                if seen(gun, on, at(hi)) - base <= SHOW_PX:
                    results.append({"ray": name, "on": on, "start": start, "way": way, "view": view, "never": True})
                    print("%-20s %-6s never shows within %.0f mm (hidden from this side?)" % (name, view, MAX_MM)); continue
                while hi - lo > STEP_MM:
                    mid = (lo + hi) / 2
                    if seen(gun, on, at(mid)) - base > SHOW_PX: hi = mid
                    else: lo = mid
                dist = (lo + hi) / 2 + BALL_MM
                pt = at(dist)
                results.append({"ray": name, "on": on, "start": start, "way": way, "view": view, "dist": round(dist, 1), "point": [round(c, 1) for c in pt]})
                print("%-20s %-6s surface %.1f mm out: %s" % (name, view, dist, [round(c, 1) for c in pt]))
    finally:
        if before is not None:
            tmp = GS + ".new"; json.dump(before, open(tmp, "w")); os.replace(tmp, GS)
        print(hands(True))
    json.dump(results, open(out_path, "w"), indent=1)
    print("written", out_path, len(results), "rays")

if __name__ == "__main__":
    a = sys.argv[1:]
    if a and a[0] == "run": run(a[1], a[2] if len(a) > 2 else "lemi")
    elif a and a[0] == "hands": print(hands(a[1] == "on"))
    else: print(__doc__)
