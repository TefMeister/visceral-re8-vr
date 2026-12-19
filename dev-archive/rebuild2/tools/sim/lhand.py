"""lhand.py -- RE8-200 (2026-12-19): the left hand as drawn, in the gun's own frame (mm; +x the gun's left, +y up, +z to
the muzzle), from the mod's state (gunshapes.lh_gun), with each finger's gap to the gun and whether it wraps.
    python lhand.py            print it
"""
import os, sys
HERE = os.path.dirname(os.path.abspath(__file__)); sys.path.insert(0, HERE)
import evp
NAMES = ("index", "middle", "ring", "little", "thumb")
PTS = ("knuckle", "middle j", "last j", "tip")
def read(s=None):
    s = s or evp.fresh_state(0.5)
    g = s.get("gunshapes") or {}; lh = g.get("lh_gun"); w = s.get("wrap") or {}; f = s.get("fingers") or {}
    return s, g, lh, w, f
def show(s=None):
    s, g, lh, w, f = read(s)
    if not lh: print("no lh_gun in the state"); return
    gone = f.get("l_gone") or [0] * 5
    print("wrist   %7.1f %7.1f %7.1f   wrap %s" % (lh[0], lh[1], lh[2], w.get("on")))
    for i in range(5):
        if gone[i]: continue
        pts = ["%s (%6.1f %6.1f %6.1f)" % (PTS[k], lh[3 + i * 12 + k * 3], lh[4 + i * 12 + k * 3], lh[5 + i * 12 + k * 3]) for k in range(4)]
        print("%-6s gap to gun %6.1f mm, bend %5.1f, toward %5.2f | %s" % (NAMES[i], (w.get("gun_mm") or [0]*5)[i], (f.get("l_bend") or [0]*5)[i], (w.get("toward") or [0]*5)[i], "  ".join(pts)))
if __name__ == "__main__":
    show()
