# 2026-12-20 (RE8-200): kept from the LEMI thumb fix; see modding-notes/HAND-HOLD-PLAYBOOK.md
"""holdmath.py: the right hand IK target in the gun frame, from a known hold and the docked left target (frame 0)."""
import json, os, sys
sys.path.insert(0, os.path.expanduser("~/github-backups/visceral-re8-vr/dev-archive/rebuild2/tools/sim"))
from placer import qmul, qconj, qrot, norm
def inv(p, q): qi = qconj(q); return [-c for c in qrot(qi, p)], qi
def mul(a, b):  # pose a * pose b
    return [a[0][i] + qrot(a[1], b[0])[i] for i in range(3)], norm(qmul(a[1], b[1]))
OLD = ([-0.05704, -0.09846, 0.01652], [0.521387, 0.225671, 0.816256, 0.104662])   # the slide-left hold in gripdata.txt (b281)
if __name__ == "__main__":
    import evp
    from partproof import setcmd
    if sys.argv[1] == "rig":   # docked on slide-left at frame 0: R_gun = L * H^-1
        setcmd(puppet=1, lg=1, zone="slide-left", move="rack-left", step=0); import time; time.sleep(2.0)
        s = evp.fresh_state(0.8); L = (s["ltarget_gun"][0:3], s["ltarget_gun"][3:7])
        R = mul(L, inv(*OLD)); json.dump({"R": R, "L": L}, open(os.path.join(os.path.dirname(__file__), "rig.json"), "w"))
        print("right target in gun frame (mm):", [round(c * 1000, 1) for c in R[0]], [round(c, 4) for c in R[1]])
    elif sys.argv[1] == "hold":   # the puppet pose now (gun frame) as a hold in the right target's frame
        R = json.load(open(os.path.join(os.path.dirname(__file__), "rig.json")))["R"]
        d = evp.load(); p = d["pose"]; P = (p[0:3], p[3:7])
        H = mul(inv(*R), P)
        row = sys.argv[2] if len(sys.argv) > 2 else "slide-left"
        print(("hold ri3046_Inventory %s " % row) + "%.5f %.5f %.5f %.6f %.6f %.6f %.6f" % tuple(H[0] + H[1]))
