"""partapp.py -- RE8-140's proof THROUGH THE APP (2026-12-14): Enhanced VR Presence driven from outside by messages to
its own buttons (evpdrive.py: never the real mouse or keyboard, never a window brought forward), the mod's answer read
from evp_state.json (partproof.py's sums), pictures of the app and of the game.

    python partapp.py list                 every visible control's words (to find a button)
    python partapp.py click "<words>" ...  click those buttons in order, 0.5 s apart
    python partapp.py steps <n>            "step on" n times (n < 0: "step back")
    python partapp.py band <which> <part>  press the hand band's slider <which> (0 left/right, 1 down/up, 2 back/front,
                                           3 tilt, 4 turn, 5 roll; or its name) at <part> of its width (0 = left end,
                                           0.5 = the middle = 0, 1 = right end): the old nudge / turn buttons are gone (498645c)
    python partapp.py read                 the part, the hand in the gun's axes, the spot, the pose file, the first finger joints
    python partapp.py shot <name>          a picture of the app's window and one of the game's, into the pictures folder
"""
import os, sys, time
HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
import ctypes
from ctypes import wintypes
import evpdrive as E, evp, partproof as P

BAND = ["left/right", "down/up", "back/front", "tilt", "turn", "roll"]

def band_sliders():
    """the hand band's six sliders, in the band's order: the only visible text-less controls shaped 196 x 44
    (enhanced-vr-presence tools/look_handband.py), sorted by row then column"""
    out = []
    for h, k, t in E.controls():
        r = wintypes.RECT(); E.u.GetWindowRect(h, ctypes.byref(r))
        w, ht = r.right - r.left, r.bottom - r.top
        if ht and t == "" and abs(w / ht - 196 / 44) < 0.03 and E.u.IsWindowVisible(h): out.append((r.top, r.left, h))
    out.sort()
    if len(out) != 6: raise RuntimeError("found %d band sliders, not 6" % len(out))
    return [h for _, _, h in out]

def band(which, part):
    """a click posted at <part> of the slider's width (never the real mouse)"""
    i = which if isinstance(which, int) else BAND.index(which.replace(" ", ""))
    h = band_sliders()[i]
    r = wintypes.RECT(); E.u.GetClientRect(h, ctypes.byref(r))
    lp = ((r.bottom // 2) << 16) | int(r.right * max(0.0, min(1.0, part)))
    E.u.PostMessageW(h, 0x0201, 1, lp); time.sleep(0.05); E.u.PostMessageW(h, 0x0202, 0, lp); time.sleep(0.5)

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
    elif a[0] == "band":
        band(int(a[1]) if a[1].isdigit() else a[1], float(a[2]))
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
