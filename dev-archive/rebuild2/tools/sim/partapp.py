"""partapp.py -- RE8-140's proof THROUGH THE APP (2026-12-14): Enhanced VR Presence driven from outside by messages to
its own buttons (evpdrive.py: never the real mouse or keyboard, never a window brought forward), the mod's answer read
from evp_state.json (partproof.py's sums), pictures of the app and of the game.

    python partapp.py list                 every visible control's words (to find a button)
    python partapp.py click "<words>" ...  click those buttons in order, 0.5 s apart
    python partapp.py steps <n>            "step on" n times (n < 0: "step back")
    python partapp.py read                 the part, the hand in the gun's axes, the spot, the pose file, the first finger joints
    python partapp.py shot <name>          a picture of the app's window and one of the game's, into the pictures folder
"""
import os, sys, time
HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
import evpdrive as E, evp, partproof as P

def read():
    s = evp.fresh_state(0.7)
    part = s.get("part") or {}
    fmt = lambda v: "none" if v is None else " ".join("%7.1f" % (x * 1000) for x in v)
    lj = s.get("lj")
    print("pulled %s by %s | joint (mm) %s | target in gun (mm) %s | hand in gun (mm) %s | spot '%s' pose '%s' | move '%s' step %s | index knuckle/middle/tip curl %s" % (
        part.get("p"), part.get("by"), fmt(s.get("part_at")), fmt(P.in_gun(s, "ltarget_w")), fmt(P.in_gun(s, "lhand_w")), s.get("lspot"), s.get("lpose"),
        s.get("move"), s.get("step"), "none" if not lj else "%.1f %.1f %.1f" % (lj[2], lj[5], lj[8])))
    return s

if __name__ == "__main__":
    a = sys.argv[1:]
    if not a: print(__doc__)
    elif a[0] == "list":
        for h, k, t in E.controls():
            if t and E.u.IsWindowVisible(h): print(repr(t[:90]))
    elif a[0] == "click":
        for w in a[1:]:
            E.click(w); time.sleep(0.5)
        read()
    elif a[0] == "steps":
        n = int(a[1])
        for _ in range(abs(n)):
            E.click("step on" if n > 0 else "◀ step back"); time.sleep(0.06)
        read()
    elif a[0] == "read": read()
    elif a[0] == "shot":
        os.makedirs(P.PICS, exist_ok=True)
        E.shot(os.path.join(P.PICS, a[1] + "-app.png"))
        print(P.shot(a[1] + "-game"))
