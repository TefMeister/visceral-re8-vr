"""gsfit.py -- RE8-198 (2026-12-19): the LEMI's collision shapes as a table, written to the game's gunshapes.json (the same
file the app's Collision tab writes). The table is where the fitting is done by script, picture after picture
(gunview.py); the app then tunes any one of them by hand.

    python gsfit.py write [--pick N] [--only a,b] [--grow mm]   write the table into gunshapes.json (other guns kept)
    python gsfit.py list

Each row: name, joint ("" = the gun itself), centre x, y, z (mm in that joint's frame: +x the gun's left, +y up, +z to the
muzzle), length mm, radius mm, yaw, pitch (degrees: 0 / 0 = along z, the barrel; pitch 90 = straight up).
The LEMI's joints (q_gunjoints.lua, 2026-12-19, gun frame, mm): Body 0, 6.4, 9.1; Slide 0, 47.4, 58.6 (no turn); Magazine
0, 6.4, 9.1 tilted 18 deg; Bullet (magazine's top) 0, 39.5, 13.6; Trigger 0, 25.6, 55.4; Hammer 0, 40.3, -16.1;
muzzle 0, 52.5, 128.6.
"""
import json, os, sys
DATA = r"C:\Steam\steamapps\common\Resident Evil Village BIOHAZARD VILLAGE\reframework\data\visceral_re8"
GUN = "ri3046_Inventory"

# FITTED 2026-12-19 from gsprobe.py's 143 surface samples (scratch lemi-surface.json; numbers in the note of the day).
# The slide's rows are in the slide's own frame (the gun's axes, its origin at the gun's 0, 47.4, 58.6), so they ride the
# slide when it is racked. The slide: 22 mm wide (x -11..11), its top 17 mm above the slide joint with ~7 mm round top
# edges, its bottom about -12; from the gun's z -22 (behind the hammer) to 132 (the muzzle): slide z -80.6..73.4.
SZ, SL = -3.6, 154.0          # the slide's middle along z and its whole length, slide frame
def slide_row(name, x, y, r):
    return (name, "Slide", x, y, SZ, SL - 2 * r, r, 0, 0)
LEMI = [
    slide_row("slide top edge left", 4.0, 10.0, 7.0),
    slide_row("slide top edge right", -4.0, 10.0, 7.0),
    slide_row("slide top middle", 0.0, 10.5, 6.5),
    ("slide rear sight", "Slide", 0.0, 16.1, -66.0, 10.0, 4.0, 90, 0),
] + [slide_row("slide %s side %d" % (side, i + 1), sx, y, 6.0) for side, sx in (("left", 5.0), ("right", -5.0)) for i, y in enumerate((6.0, 2.0, -2.0, -6.0))] + [
    # the frame under the slide, the gun's own frame ("" = the gun itself)
    ("dust cover left",      "",  4.0, 31.0, 103.0, 30.0, 6.0, 0, 0),
    ("dust cover right",     "", -4.0, 31.0, 103.0, 30.0, 6.0, 0, 0),
    ("frame left",           "",  6.7, 30.0,  60.0, 50.0, 6.0, 0, 0),
    ("frame right",          "", -6.7, 30.0,  60.0, 50.0, 6.0, 0, 0),
    ("frame top of grip left",  "",  8.5, 28.0,  0.0, 40.0, 6.3, 0, 0),
    ("frame top of grip right", "", -8.5, 28.0,  0.0, 40.0, 6.3, 0, 0),
    ("frame back left",      "",  8.5, 18.0,  2.0, 30.0, 6.3, 0, 0),
    ("frame back right",     "", -8.5, 18.0,  2.0, 30.0, 6.3, 0, 0),
    # the trigger guard: its bottom bar (outer edge y -5 at z 35..80) and its front, rising to the frame
    ("trigger guard bottom", "",  0.0, -2.2,  55.0, 34.0, 4.0, 0, 0),
    ("trigger guard back corner", "", 0.0, -5.0, 38.0, 0.0, 5.0, 0, 0),
    ("trigger guard front",  "",  0.0, 12.5,  81.0, 27.7, 4.0, 0, 77.5),
]
# the grip: measured in the MAGAZINE's frame (tilted 17.95 deg about x at the gun's 0, 6.4, 9.1) but it is the gun's,
# so it is written on the gun itself (a pulled magazine must not take the grip with it). 31 mm wide above, 26 below,
# its front 22.6, its back -30 (mag frame z), down to about -71 (the heel lower)
MAG_AT, MAG_DEG = (0.0, 6.4, 9.1), 17.95
GRIP = []
for part, (y0, y1, hx) in (("upper", (-5.0, -38.0, 5.5)), ("lower", (-38.0, -63.0, 3.0))):
    back = -18.5 if part == "upper" else -21.0          # the back strap: -28.5 above, -31 below (measured -27.7 .. -32.6)
    for z in (12.6, 4.5, -3.5, -11.5, back):
        lo = y1
        for x in (hx, -hx):
            GRIP.append(("grip %s z%.0f %s" % (part, z, "left" if x > 0 else "right"), x, (y0 + lo) / 2, z, y0 - lo, 10.0))
    for z in (12.6, back):
        GRIP.append(("grip %s z%.0f middle" % (part, z), 0.0, (y0 + y1) / 2, z, y0 - y1, 10.0))

def mag_to_gun(x, y, z):
    import math
    c, s = math.cos(math.radians(MAG_DEG)), math.sin(math.radians(MAG_DEG))
    return (MAG_AT[0] + x, MAG_AT[1] + y * c - z * s, MAG_AT[2] + y * s + z * c)
for name, x, y, z, ln, r in GRIP:
    gx, gy, gz = mag_to_gun(x, y, z)
    LEMI.append((name, "", gx, gy, gz, ln, r, 0, 90.0 - MAG_DEG))

# THE M1897 (ri3036), FITTED 2026-12-19 from gsprobe.py's m1897 set (138 lines; scratch m1897-surface.json, kept beside
# this file): gun frame, mm. The pump rides its own joint (Reload_Slider, at 0, 16.4, 450.8), so it moves when pumped.
import math as _m
_P = _m.degrees(_m.atan2(0.53, 0.85))   # the wrist's slope (its middle line rises toward the receiver)
def _wrist(name, x, off):
    # the wrist's middle line through (z -20, y -17.6) .. (z 20, y 7.3); `off` mm across it (toward the top: +)
    cy, cz = -1.6 + off * 0.85, 0.0 - off * 0.53
    return (name, "", x, cy, cz, 96.0, 9.5, 0, _P)
M1897 = [
    ("barrel", "", 0.0, 48.0, 521.0, 484.0, 14.0, 0, 0),
    ("magazine tube rear", "", 0.0, 17.4, 311.0, 72.0, 13.0, 0, 0),
    ("magazine tube front", "", 0.0, 17.4, 600.0, 94.0, 13.0, 0, 0),
    ("pump", "Reload_Slider", 0.0, 1.1, 2.0, 136.0, 24.0, 0, 0),
] + [("receiver top edge %s" % s_, "", sx, 52.5, 160.0, 186.0, 7.0, 0, 0) for s_, sx in (("left", 8.5), ("right", -8.5))] + [
    ("receiver %s side %d" % (s_, i + 1), "", sx, y, 160.0, 188.0, 6.0, 0, 0) for s_, sx in (("left", 9.5), ("right", -9.5)) for i, y in enumerate((44.0, 36.0, 28.0, 20.0))] + [
    ("receiver shield left", "", 11.5, 37.0, 222.0, 20.0, 6.5, 0, 0),
    ("receiver shield right", "", -11.5, 37.0, 222.0, 20.0, 6.5, 0, 0),
    ("trigger guard bottom", "", 0.0, -1.0, 72.0, 50.0, 4.0, 0, 0),
    ("pump rear taper", "Reload_Slider", 0.0, 1.0, -88.0, 8.0, 19.5, 0, 0),
    ("pump front taper", "Reload_Slider", 0.0, 1.0, 88.0, 8.0, 19.5, 0, 0),
    ("receiver top front", "", 0.0, 58.0, 236.0, 36.0, 7.0, 0, 0),
    ("receiver rear left", "", 5.0, 30.0, 45.0, 16.0, 11.5, 0, 0),
    ("receiver rear right", "", -5.0, 30.0, 45.0, 16.0, 11.5, 0, 0),
    ("carrier under the port", "", 0.0, 6.0, 224.0, 26.0, 7.0, 0, 0),
    ("bayonet lug", "", 0.0, -3.0, 662.0, 10.0, 9.0, 0, 0),
    ("receiver bottom ahead of the trigger", "", 0.0, 18.0, 112.0, 50.0, 6.0, 0, 0),
    ("stock front left", "", 4.0, -8.0, -68.0, 20.0, 11.0, 0, 0),
    ("stock front right", "", -4.0, -8.0, -68.0, 20.0, 11.0, 0, 0),
] + [_wrist("wrist %s %s" % (s_, h), sx, off) for s_, sx in (("left", 4.5), ("right", -4.5)) for h, off in (("low", -10.0), ("middle", 0.0), ("high", 10.0))]
TABLES = {GUN: None, "ri3036_Inventory": M1897}

def rows(only=None, grow=0.0, table=None):
    out = []
    for name, on, x, y, z, ln, r, yaw, pitch in (table if table is not None else LEMI):
        if only and not any(o in name for o in only): continue
        out.append({"name": name, "on": on, "x": round(x / 1000, 5), "y": round(y / 1000, 5), "z": round(z / 1000, 5),
                    "len": round(ln / 1000, 5), "r": round((r + grow) / 1000, 5), "yaw": yaw, "pitch": pitch})
    return out

def write(pick=-1, only=None, grow=0.0):
    p = os.path.join(DATA, "gunshapes.json")
    try: all_ = json.load(open(p))
    except Exception: all_ = {}
    all_.setdefault("guns", {})[GUN] = rows(only, grow)
    all_["guns"]["ri3036_Inventory"] = rows(only, grow, M1897)
    all_["sel"] = pick
    all_["show"] = True
    tmp = p + ".new"
    json.dump(all_, open(tmp, "w"), indent=1)
    os.replace(tmp, p)
    print("written: %d shapes on the LEMI, picked %d" % (len(all_["guns"][GUN]), pick))

if __name__ == "__main__":
    a = sys.argv[1:]
    if not a or a[0] == "list":
        for i, r in enumerate(LEMI): print(i, r)
    elif a[0] == "write":
        pick = int(a[a.index("--pick") + 1]) if "--pick" in a else -1
        only = a[a.index("--only") + 1].split(",") if "--only" in a else None
        grow = float(a[a.index("--grow") + 1]) if "--grow" in a else 0.0
        write(pick, only, grow)
