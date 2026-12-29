"""healgrab.py -- 2026-12-29: praydog's own heal gesture (REFramework, RE8VR::update_heal_gesture): RG pressed with the right hand
within 35 cm of the head and a little behind it, a med in the case, takes away what is in the hand and puts the med bottle there.
    python healgrab.py       the LEMI in the hand, RG at four places round the head; what is in the hand after it. Under a minute.
Needs what knifeempty.py needs. PASS = no bottle comes into the hand anywhere, and only our own holsters take the gun (F-727; lua/re8_vr.lua has the gesture off).
"""
import os, sys, time
HERE = os.path.dirname(os.path.abspath(__file__)); sys.path.insert(0, HERE)
import medround as M, playround as T, rackround as R, seconds as S

PLACES = {"behind the head, right": [0.14, 1.66, 0.20], "beside the ear, a little behind": [0.20, 1.62, 0.08],
          "behind the head, left": [-0.12, 1.62, 0.20], "in front of the face": [0.10, 1.55, -0.25]}
if __name__ == "__main__":
    if int(float(S.count(S.MED) or 0)) < 1: S.give(S.MED, 2)
    try:
        for say, place in PLACES.items():
            T.gun(97158149, 1.0); before = T.name(); n0 = T.log_len()
            T.right(place, 0.3); R.pup("set", "rg=1"); seen = []; t0 = time.time()
            while time.time() - t0 < 1.0: seen.append(T.name() or "-"); time.sleep(0.05)
            hangs = M.mesh()
            R.pup("set", "rg=0"); time.sleep(0.5); after = T.name(); T.right(T.HOLD_R, 0.3)
            words = S.words(n0)
            ours = "gunpick: holsters: RG" in words    # one of our own holsters did it, and says so (the right shoulder lies in the ring)
            T.check("ri1020" not in hangs and (after == before or ours), "%s: '%s' -> '%s'%s, hanging in the hand: %s (seen: %s) | %s" % (say, before, after, " by our own holster" if ours else "", hangs, " ".join(sorted(set(seen))), words[:160]))
    finally: R.pup("set", "rg=0", "lg=0", "rt=0"); R.pup("hold", "village")
    print("PASS" if not T.bad else "FAIL: %d of the places" % len(T.bad))
