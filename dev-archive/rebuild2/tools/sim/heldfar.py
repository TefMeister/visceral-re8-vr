"""heldfar.py -- 2026-12-23: DOES WHAT THE LEFT HAND HOLDS STAY IN THE HAND WHEN THE ARM STRETCHES? A shell (M1897) or a
fresh magazine (a magazine gun) is taken at the pouch, the left controller goes from near to far, and at each stop the
distance from the drawn hand to the thing held is read. Past the arm's own reach (0.549 m) the arm stretches; what is held
must stay as far from the hand as it was near. PASS = the distance changes less than 3 cm.
    python heldfar.py M1897 | M1911 ...      (names as in maground.py, or M1897)
Needs Village in play on the OpenXR Simulator (puppet.py run) and evp.py run; the app closed.
"""
import os, sys, time
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import evp, maground as M, rackround as R
name = sys.argv[1]; shell = name.lower() == "m1897"
item = 2838037082 if shell else next(g for g in M.GUNS if g[0].lower() == name.lower())[1]
kept = M.keep_learned()
try:
    d = evp.load(); M.say(cmd="gun:%d" % item, cmd_seq=int(d.get("cmd_seq", 0)) + 1, puppet=0, lg=0, zone="", pose=None)
    R.pup("hold", "village"); time.sleep(6)
    if not shell: R.pup("tap", "b", "0.12"); time.sleep(2.5)
    R.glide([-0.30, 1.10, -0.10] if shell else [-0.20, 1.08, -0.02]); R.pup("set", "lg=1"); time.sleep(1.0)
    off = []
    for z in (-0.20, -0.35, -0.50, -0.65, -0.80):
        R.glide([-0.35, 1.30, z], 0.4); s = evp.fresh_state(0.4)
        held = s["shells"]["shell_w"][:3] if shell else s["mag_w"][:3]
        st = s["shells"]["st"] if shell else s.get("mag")
        off.append(evp.dist(held, s["lhand_w"][:3]))
        print("hand %.2f m from the shoulder: held thing %.3f m from the hand (state %s)" % (evp.dist(s["lshoulder_w"][:3], s["lhand_w"][:3]), off[-1], st))
    print("PASS" if max(off) - min(off) < 0.03 else "FAIL", "(the distance changes by %.1f cm)" % ((max(off) - min(off)) * 100))
finally:
    R.pup("hold", "village", ); R.pup("set", "lg=0"); time.sleep(0.8); M.put_learned_back(kept)
