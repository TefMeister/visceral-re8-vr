"""flicklook.py -- RE8-246 T1 (2026-12-23): LOOK AT THE RIGHT THUMB'S FLICK. tablets.txt's flick is made 3 s long for the
test (the angle as it is), the simulator's head flies to the grip, a picture at rest, B tapped, a picture at the flick's
peak, the thumb's joint angles read all the way. tablets.txt and wall.txt are put back byte for byte.
    python flicklook.py <picture folder> [degrees]
Needs Village in play on the OpenXR Simulator with a magazine gun in hand (puppet.py run, evp.py run); the app closed.
"""
import os, re, sys, time
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import evp, gameshot, gunview, rackround as R
out = sys.argv[1]; os.makedirs(out, exist_ok=True); deg = float(sys.argv[2]) if len(sys.argv) > 2 else 14.0
T, W = os.path.join(evp.DATA, "tablets.txt"), os.path.join(evp.DATA, "wall.txt")
old = {p: open(p, "rb").read() for p in (T, W)}
def grab(n): gameshot.grab()[0].save(os.path.join(out, n + ".png"))
def tip(s): return [round(a, 1) for a in s["rj"]]
try:
    open(T, "wb").write(re.sub(rb"(?m)^flick .*?(\r?)$", b"flick %g 3.0\\1" % deg, old[T]))
    open(W, "wb").write(re.sub(rb"1(\s*)$", b"0\\1", old[W]))
    home = evp.fresh_state().get("hmd_room") or [0, 1.7, 0]
    R.pup("set", "wobble=0"); d = evp.load(); d["fly"] = 1; evp.save(d); time.sleep(3.0)
    m = evp.room_map(); print("map", m)
    for v in ("left", "back", "ul"):
        gunview.shot(os.path.join(out, "rest"), [v], 24, [0, 30, -30])
    a = evp.fresh_state(0.3); R.pup("tap", "b", "0.12"); t0 = time.time(); best = (0, a); got = False
    while time.time() - t0 < 3.6:
        s = evp.state(); f = s["bbutton"]["flick"]
        if abs(f) > abs(best[0]): best = (f, s)
        if not got and time.time() - t0 > 1.4: grab("peak-ul"); got = True; print("picture at %.2f s, flick %.1f degrees" % (time.time() - t0, evp.state()["bbutton"]["flick"]))
        time.sleep(0.05)
    print("biggest flick read %.1f degrees; mag %s" % (best[0], best[1].get("mag")))
    A, B = tip(a), tip(best[1])
    print("right hand joints that moved (index: rest -> peak):", {i: (x, y) for i, (x, y) in enumerate(zip(A, B)) if abs(x - y) > 0.5})
finally:
    for p, b in old.items(): open(p, "wb").write(b)
    evp.head([0.0, 1.7, 0.0, 0.0, 0.0]); time.sleep(0.6)
    d = evp.load(); d["fly"] = 0; evp.save(d); R.pup("set", "wobble=0.002"); R.pup("hold", "village")
    print("files back:", all(open(p, "rb").read() == b for p, b in old.items()))
