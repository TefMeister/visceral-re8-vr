"""partproof.py -- the proof run for RE8-140 (2026-12-14): a part's move played from outside, as the app's slider would.

Needs: Village in play on the OpenXR Simulator with a gun in hand, puppet.py run (the robot holds the gun), and the
keeper `python evp.py run` going (it rewrites evp.json; the app itself must NOT be open: both write that file).

    python partproof.py look [side] [cm]      fly the head to look at the gun: side = left | right | top | back (default left), cm away (default 30)
    python partproof.py home                  the head back, the fly switch off
    python partproof.py play <row> <move> [frames...]   the hand onto the row (part, slide-left, grip), the move on the
                                              given frames (default 0 15 30 45 60): prints, per frame, how far the mod
                                              says the part is pulled, where the part's joint stands as drawn, and
                                              where the hand's target and the drawn hand are in the GUN's own axes
    python partproof.py shot <name>           a picture of the game's window into the pictures folder
    python partproof.py free                  the hand free again
It never brings the game's window forward and never touches the real mouse or keyboard.
"""
import json, math, os, sys, time
HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
import evp

PICS = os.path.join(os.environ.get("TEMP", HERE), "re8-140-pictures")

def setcmd(**kw):
    d = evp.load()
    d.update(kw)
    evp.save(d)

def qrot_inv(q, v):
    """v turned by the inverse of the unit quaternion q (x y z w)"""
    x, y, z, w = -q[0], -q[1], -q[2], q[3]
    tx, ty, tz = 2 * (y * v[2] - z * v[1]), 2 * (z * v[0] - x * v[2]), 2 * (x * v[1] - y * v[0])
    return [v[0] + w * tx + (y * tz - z * ty), v[1] + w * ty + (z * tx - x * tz), v[2] + w * tz + (x * ty - y * tx)]

def in_gun(s, key):
    g, p = s.get("gun_w"), s.get(key)
    if not g or not p: return None
    return qrot_inv(g[3:7], [p[i] - g[i] for i in range(3)])

def look(side="left", cm=30.0):
    m = evp.load(evp.MAP, {})
    if "yaw" not in m: m = evp.room_map()
    setcmd(fly=1)
    time.sleep(0.6)
    s = evp.fresh_state()
    g = evp.to_room(m, s["gun_w"])
    d = cm / 100.0
    off = {"left": [-d, 0.06, 0.0], "right": [d, 0.06, 0.0], "top": [0.0, d, 0.02], "back": [0.0, 0.08, d]}[side]
    h = [g[0] + off[0], g[1] + off[1], g[2] + off[2]]
    dx, dy, dz = g[0] - h[0], g[1] - h[1], g[2] - h[2]
    yaw = math.degrees(math.atan2(-dx, -dz))
    pitch = math.degrees(math.atan2(dy, math.hypot(dx, dz)))
    # in steps: a head that jumps more than 25 cm in one frame is taken for a re-centre
    cur = m.get("head", evp.HOME_HEAD)
    n = max(2, int(evp.dist(cur, h) / 0.15) + 1)
    for i in range(1, n + 1):
        k = i / n
        evp.head([cur[j] + (h[j] - cur[j]) * k for j in range(3)] + [yaw, pitch])
        time.sleep(0.12)
    print("the head looks at the gun from the %s, %.0f cm" % (side, cm))

def home():
    m = evp.load(evp.MAP, {})
    cur, h = m.get("head", evp.HOME_HEAD), m.get("home", evp.HOME_HEAD)
    n = max(2, int(evp.dist(cur, h) / 0.15) + 1)
    for i in range(1, n + 1):
        k = i / n
        evp.head([cur[j] + (h[j] - cur[j]) * k for j in range(3)] + [0, 0])
        time.sleep(0.12)
    time.sleep(0.5)
    setcmd(fly=0)
    print("the head is home, the fly switch off")

def shot(name):
    import gameshot
    os.makedirs(PICS, exist_ok=True)
    img, rect = gameshot.grab()
    path = os.path.join(PICS, name + ".png")
    img.save(path)
    print(path)
    return path

def play(row, move, frames):
    setcmd(puppet=1, lg=1, zone=row, move=move, step=0)
    time.sleep(1.2)
    rows = []
    for f in frames:
        setcmd(step=f)
        s = evp.fresh_state(0.8)
        part = s.get("part") or {}
        t, h = in_gun(s, "ltarget_w"), in_gun(s, "lhand_w")
        rows.append((f, part.get("p"), s.get("part_at"), t, h, s.get("lspot"), s.get("lpose"), s.get("dock")))
        fmt = lambda v: "none" if v is None else " ".join("%7.1f" % (x * 1000) for x in v)
        print("frame %2d  pulled %s  by %s  joint at (mm) %s  target in gun (mm) %s  hand in gun (mm) %s  spot '%s' pose '%s' dock %s" %
              (f, "%.3f" % part["p"] if "p" in part else "?", part.get("by"), fmt(s.get("part_at")), fmt(t), fmt(h), s.get("lspot"), s.get("lpose"), s.get("dock")))
    return rows

if __name__ == "__main__":
    a = sys.argv[1:]
    if not a: print(__doc__)
    elif a[0] == "look": look(a[1] if len(a) > 1 else "left", float(a[2]) if len(a) > 2 else 30.0)
    elif a[0] == "home": home()
    elif a[0] == "shot": shot(a[1])
    elif a[0] == "play": play(a[1], a[2], [int(x) for x in a[3:]] or [0, 15, 30, 45, 60])
    elif a[0] == "free":   # 2026-12-20: also clears placer.py's pose (a pose left set blocks the app's slider: part_step)
        setcmd(puppet=0, lg=0, zone="", move="", step=0, pose=None); print("the hand is free")
