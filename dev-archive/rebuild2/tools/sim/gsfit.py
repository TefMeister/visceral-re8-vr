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

# the slide joint sits at y 47.4, z 58.6 of the gun: slide rows are given in the slide's own frame (the same axes)
LEMI = [
    # name                  joint    x      y      z      len    r     yaw  pitch
    ("slide top left",     "Slide",  6.0,  14.0,  -4.0, 120.0,  7.0,  0,   0),
    ("slide top right",    "Slide", -6.0,  14.0,  -4.0, 120.0,  7.0,  0,   0),
    ("slide low left",     "Slide",  6.0,  -2.0,  -4.0, 120.0,  7.0,  0,   0),
    ("slide low right",    "Slide", -6.0,  -2.0,  -4.0, 120.0,  7.0,  0,   0),
    ("frame left",         "",       6.0,  30.0,  45.0,  90.0,  7.0,  0,   0),
    ("frame right",        "",      -6.0,  30.0,  45.0,  90.0,  7.0,  0,   0),
    ("trigger guard",      "",       0.0,   8.0,  60.0,  35.0,  5.0,  0,   0),
    ("guard front",        "",       0.0,  18.0,  80.0,  20.0,  5.0,  0,  90),
    ("grip front left",    "Magazine",  6.0, -25.0,  18.0, 70.0, 9.0,  0,  90),
    ("grip front right",   "Magazine", -6.0, -25.0,  18.0, 70.0, 9.0,  0,  90),
    ("grip back left",     "Magazine",  6.0, -25.0,  -8.0, 70.0, 9.0,  0,  90),
    ("grip back right",    "Magazine", -6.0, -25.0,  -8.0, 70.0, 9.0,  0,  90),
]

def rows(only=None, grow=0.0):
    out = []
    for name, on, x, y, z, ln, r, yaw, pitch in LEMI:
        if only and not any(o in name for o in only): continue
        out.append({"name": name, "on": on, "x": round(x / 1000, 5), "y": round(y / 1000, 5), "z": round(z / 1000, 5),
                    "len": round(ln / 1000, 5), "r": round((r + grow) / 1000, 5), "yaw": yaw, "pitch": pitch})
    return out

def write(pick=-1, only=None, grow=0.0):
    p = os.path.join(DATA, "gunshapes.json")
    try: all_ = json.load(open(p))
    except Exception: all_ = {}
    all_.setdefault("guns", {})[GUN] = rows(only, grow)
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
