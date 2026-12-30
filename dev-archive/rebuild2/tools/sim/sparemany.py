"""sparemany.py -- RE8-273 (2026-12-30): BOTH GUNS FIRED IN THE SAME FRAME, MANY TIMES, by the robot. The spare's shot is made on the game's helper threads, beside the
game's own shot of the right hand (sparefire.h): this is the check that the two do not get in each other's way. Under a minute.
    python sparemany.py [rounds, 6 each unless said]
LEMI in the left hand, M1911 in the right: LT and RT pulled together, 6 rounds a gun, both filled again between. Counted: every round of both, the mod's own count of its
shots, shots the game broke off, new errors in the log, is the game still answering.
"""
import os, sys, time
HERE = os.path.dirname(os.path.abspath(__file__)); sys.path.insert(0, HERE)
import evp, playround as P, rackround as R, secondgun as G, spareshot as S
def main(times):
    went = [0, 0]; n0 = P.log_len(); f0 = evp.fresh_state(0.3).get("sparefire") or {}
    for i in range(times):
        if G.spare().get("out"): G.press()
        if not P.gun(G.LEMI, 2.0): return
        R.load(6); G.unslot(G.LEMI)
        if not P.gun(G.M1911, 2.0): return
        R.load(6); G.press(); G.mirrored_hold(); a = S.look()
        if not P.check(G.spare().get("out") is True and a[0] >= 6 and a[1] >= 6, "round %d: the spare has %d, the other %d" % (i + 1, a[0], a[1])): return
        for _ in range(6): R.pup("set", "lt=1", "rt=1"); time.sleep(0.1); R.pup("set", "lt=0", "rt=0"); time.sleep(0.5)
        time.sleep(0.4); b = S.look(); went[0] += a[0] - b[0]; went[1] += a[1] - b[1]
    f = evp.fresh_state(0.3).get("sparefire") or {}; d = {k: f.get(k, 0) - f0.get(k, 0) for k in ("shots", "failed", "inside", "at_gate", "helper")}
    e = [l for l in P.log_since(n0, "Exception name", "exception")]
    P.check(went[0] == 6 * times and d["shots"] == went[0], "the spare: %d rounds went in %d pulls, the mod counted %s" % (went[0], 6 * times, d))
    P.check(went[1] >= 5 * times, "the right hand: %d rounds went in %d pulls" % (went[1], 6 * times)); P.check(d["failed"] == 0 and d["at_gate"] == 0 and not e, "broken off %d, at the gate %d, error lines %d %s" % (d["failed"], d["at_gate"], len(e), [l[-90:] for l in e[:2]]))
    G.press(); P.gun(G.LEMI, 2.5); print("      the LEMI back in its holster: " + G.reslot(G.LEMI))
if __name__ == "__main__":
    try: main(int(sys.argv[1]) if len(sys.argv) > 1 else 3)
    finally: R.pup("set", "lt=0", "rt=0"); R.pup("hold", "village")
    print("PASS" if not P.bad else "FAIL: %d of the checks" % len(P.bad)); sys.exit(1 if P.bad else 0)
