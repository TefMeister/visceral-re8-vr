"""rackcheck.py -- RE8-199 / RE8-200 (2026-12-19): the left hand on a row of the gun, a move stepped frame by frame (as the
app's slider does), and at every frame each LEFT finger's gap to the gun's collision shapes, its bend and whether it wraps.
    python rackcheck.py <row> <move> [first last step] [settle_s]
Needs what partproof.py needs (puppet.py run, `python evp.py run`, the app closed).
2026-12-20 (F-488 day, Tefa's b279 test: the rack hand "clipping through the gun" while this check said 0-1.4 mm): the
wrap's gun_mm counts only each finger's two OUTER bones (fingermath.h first_bone = 1); the knuckle bone was never
measured and sat 8-20 mm inside the slide. Now each finger shows BOTH: "outer" (the wrap's) and "whole" (every bone,
gunshapes l_mm), and a frame with any bone more than INSIDE_MM inside the gun is marked INSIDE.
"""
import json, os, sys, time
HERE = os.path.dirname(os.path.abspath(__file__)); sys.path.insert(0, HERE)
import evp
from partproof import setcmd
NAMES = ("index", "middle", "ring", "little", "thumb")
INSIDE_MM = 1.0   # a bone deeper than this inside the gun is clipping, whatever the wrap says
def one(s):
    w = s.get("wrap") or {}; f = s.get("fingers") or {}; g = s.get("gunshapes") or {}
    gm, bend, gone = w.get("gun_mm") or [999] * 5, f.get("l_bend") or [0] * 5, f.get("l_gone") or [0] * 5
    whole = g.get("l_mm") or [999] * 5
    return w.get("on"), [(NAMES[i], gm[i], whole[i], bend[i]) for i in range(5) if not gone[i]], (s.get("part") or {}).get("p")
def run(row, move, frames, settle):
    setcmd(puppet=1, lg=1, zone=row, move=move, step=frames[0]); time.sleep(1.5)
    out = []
    for fr in frames:
        setcmd(step=fr); s = evp.fresh_state(settle)
        on, fingers, p = one(s)
        out.append({"frame": fr, "wrap": on, "pulled": p, "fingers": fingers, "lspot": s.get("lspot"), "lpose": s.get("lpose")})
        inside = [f[0] for f in fingers if f[2] < -INSIDE_MM]
        print("frame %2d pulled %s wrap %-5s %s   spot '%s'%s" % (fr, "?" if p is None else "%.2f" % p, on,
              "  ".join("%s outer %5.1f whole %5.1f mm bend %5.1f" % f for f in fingers), s.get("lspot"),
              ("   INSIDE: " + ", ".join(inside)) if inside else ""))
    return out
if __name__ == "__main__":
    a = sys.argv[1:]
    first, last, step = (int(a[2]), int(a[3]), int(a[4])) if len(a) > 4 else (0, 60, 5)
    settle = float(a[5]) if len(a) > 5 else 0.8
    res = run(a[0], a[1], list(range(first, last + 1, step)), settle)
    json.dump(res, open(os.path.join(os.environ.get("TEMP", HERE), "rackcheck-last.json"), "w"), indent=1)
