"""knifeempty.py -- the knife out of EMPTY hands (note 2026-12-29a section 3): drawn at its holster with the grip kept shut, does it stay?
    python knifeempty.py [n]     n draws (3), the hand emptied before each; every weapon call of the game listed when it does not stay
Needs Village in play on the OpenXR Simulator (puppet.py run, probe.py in, robot_boot_slot.sh church-lemi) and evp.py run. About a minute.
"""
import os, sys, time
HERE = os.path.dirname(os.path.abspath(__file__)); sys.path.insert(0, HERE)
import evp, probe, playround as T, rackround as R, seconds as S

WATCH = open(os.path.join(HERE, "q_wcwatch.lua"), encoding="utf-8").read()


def where():
    """the spot (0..3) that gives the knife: second_items.txt"""
    keys = ["right_shoulder", "right_hip", "left_hip", "left_shoulder"]
    for l in open(os.path.join(evp.DATA, "second_items.txt"), encoding="utf-8"):
        w = l.split("#")[0].split()
        if len(w) == 2 and w[1] == "knife": return keys.index(w[0])
    sys.exit("second_items.txt gives the knife nowhere")


if __name__ == "__main__":
    n = int(sys.argv[1]) if len(sys.argv) > 1 else 3
    spot, spots = where(), T.spots(); T.gun(97158149, 1.5); probe.run(WATCH)
    try:
        for i in range(n):
            left = S.empty_hand(spots); probe.run(WATCH)
            n0 = T.log_len(); T.right(spots[spot]); R.pup("set", "rg=1"); seen = []; t0 = time.time()
            while time.time() - t0 < 1.6: seen.append(T.name() or "-"); time.sleep(0.05)
            R.pup("set", "rg=0"); time.sleep(0.5); got = T.name(); T.right(T.HOLD_R)
            ok = T.check("nife" in got, "draw %d with '%s' in the hand: '%s' after it (seen: %s)" % (i + 1, left, got, " ".join(sorted(set(seen)))))
            print("      " + S.words(n0)); print("      " + probe.run(WATCH).replace("\n", " | ")[:900])
    finally: R.pup("set", "rg=0", "lg=0", "rt=0"); R.pup("hold", "village")
    print("PASS" if not T.bad else "FAIL: %d of the draws" % len(T.bad))
