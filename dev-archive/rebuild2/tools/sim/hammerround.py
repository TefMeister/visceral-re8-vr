"""hammerround.py -- F-725 / RE8-348 (2026-12-29): THE M1897'S HAMMER, CARRIER, PUMP AND BOLT MOVE WITH THE HAND, NOT AFTER THE SHOT.
Every joint of the gun AS DRAWN (q_shotrec.lua at EndRendering): a shot, left alone for 2 s; the hand's pump; the LAST shot, left alone; a quick pump.
    python hammerround.py       Needs what caseround.py needs. About a minute.
"""
import atexit, math, os, sys, time
HERE = os.path.dirname(os.path.abspath(__file__)); sys.path.insert(0, HERE)
import caseround as C, evp, maground as M, playround as T, probe, rackround as R, seconds as S

Q = open(os.path.join(HERE, "q_shotrec.lua"), encoding="utf-8").read().replace('"LateUpdateBehavior"', '"EndRendering"', 1); OUT = os.path.join(evp.DATA, "shotrec.tsv")
turn = lambda q: math.degrees(2 * math.atan2(q[3], q[6]))      # about the joint's own x

def rec(act, secs=3.0):
    probe.run(Q.replace("3.0 --[[SECS]]", "%.1f --[[SECS]]" % secs)); t0 = time.time(); act(); time.sleep(max(0.0, secs + 0.5 - (time.time() - t0)))
    L = [l.rstrip("\n").split("\t") for l in open(OUT, encoding="utf-8")]; h = L[0]; rows = [r for r in L[1:] if len(r) == len(h)]
    col = lambda n: [[float(x) for x in r[h.index(n)].split()] for r in rows]
    sl, bo = col("Reload_Slider"), col("Bolt"); rest = max(p[2] for p in sl); br = max(p[2] for p in bo)
    return {"slide": [(rest - p[2]) * 1000 for p in sl], "bolt": [(br - p[2]) * 1000 for p in bo], "hammer": [turn(q) for q in col("Hammer")], "carrier": [turn(q) for q in col("Carrier")]}
def far(d): return "slide %.0f mm, bolt %.0f mm, hammer %.0f..%.0f, carrier %.0f..%.0f deg" % (max(d["slide"]), max(d["bolt"]), min(d["hammer"]), max(d["hammer"]), min(d["carrier"]), max(d["carrier"]))
def shot(): R.pup("tap", "rt", "0.2")

if __name__ == "__main__":
    atexit.register(M.put_learned_back, M.keep_learned())
    try:
        T.gun(2838037082, 1.5); print("      loaded:", R.load(0), "|", R.load(3)); m = R.hand_map(); R.pup("hold", "village"); time.sleep(1.0)
        pump = C.Pump(m, ((evp.fresh_state().get("partmoves") or [{}])[0]).get("row")); pump.dock(); pump.back(); pump.forward()
        d = rec(shot); T.check(max(d["slide"]) < 2 and max(d["bolt"]) < 2 and max(d["carrier"]) < 1 and d["hammer"][0] < -80 and abs(d["hammer"][-1]) < 2, "a shot, nobody pumps: the hammer falls and stays down, nothing else moves: " + far(d))
        d = rec(lambda: (pump.back(quick=True), pump.forward())); T.check(max(d["slide"]) > 70 and max(d["carrier"]) > 18 and d["hammer"][-1] < -80 and abs(d["carrier"][-1]) < 1, "the hand's pump: the hammer is cocked, the carrier tips up and down again: " + far(d))
        d = rec(lambda: (shot(), time.sleep(0.15), pump.back(quick=True), pump.forward()), 4.0); up = sum(1 for a, b in zip(d["slide"], d["slide"][1:]) if a < 40 <= b)
        T.check(up == 1 and d["slide"][-1] < 2 and d["hammer"][-1] < -80, "a shot and a quick pump: the pump goes back once, not again by itself (%d): %s" % (up, far(d)))
        d = rec(shot); T.check(evp.fresh_state()["shells"]["loaded"] == 0 and max(d["slide"]) < 2 and max(d["carrier"]) < 1 and abs(d["hammer"][-1]) < 2, "the LAST shot (%s left), nobody pumps: %s" % (evp.fresh_state()["shells"]["loaded"], far(d)))
        pump.back(); pump.forward(); pump.off()
    finally: R.pup("set", "rg=0", "lg=0", "rt=0", "lt=0"); R.pup("hold", "village")
    print("PASS" if not T.bad else "FAIL: %d of the checks" % len(T.bad))
