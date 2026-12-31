"""spareaside.py -- RE8-273 (2026-12-30): THE SPARE PUT ASIDE WITH ITS MAGAZINE OUT, by the robot. Under a minute.
    python spareaside.py [picture folder]
The M1911 with 3 rounds is the spare, the right hand empty; RG on the gun and B: its magazine is out, one round stays in the chamber. Then:
  draw     the LEMI is drawn with the spare still out: the LEMI's own magazine is seated, the spare still has 1 round
  fire     LT: that one round goes; LT again: a click. RT: the LEMI fires as ever
  away     LG puts it back, LG takes it out again; the right hand empty: its magazine is still out (state 4), nothing came for free
  pouch    RG at the left hip gives a magazine, it goes in, a rack is due
Needs what secondgun.py needs.
"""
import atexit, os, sys, time
HERE = os.path.dirname(os.path.abspath(__file__)); sys.path.insert(0, HERE)
import evp, maground as M, playround as P, rackround as R, secondgun as G, spareshot as S, sparework as W

def spot(): return P.grip_at(P.spots()[W.LEMI_SPOT])
def main(folder):
    if G.spare().get("out"): G.press()
    if not P.gun(G.M1911, 4.0): return
    R.load(0); print("      the M1911 loaded: " + R.load(3) + ", out of its holster: " + G.unslot(G.M1911))
    if not P.gun(G.LEMI, 3.0): return
    print("      the LEMI loaded: " + R.load(4))   # 2026-12-31: a check before it had left it empty, and an empty gun rightly does not fire
    m = R.hand_map(); R.pup("hold", "village"); time.sleep(0.6); s, _ = spot()
    if not P.check(not s.get("gun"), "the right hand is empty: in it is '%s'" % (s.get("gunname") or "")): return
    print("      " + G.press()); G.mirrored_hold(); W.right(W.AWAY)
    _, off = W.steer(m, "part", 0.5); R.pup("set", "rg=1"); time.sleep(0.8); R.pup("tap", "b", "0.12"); time.sleep(0.5); R.pup("set", "rg=0"); time.sleep(2.0); a = S.look()
    if not P.check(W.mag_state() == 4 and a[0] == 1, "the magazine is out (state %d), %d round in the chamber" % (W.mag_state(), a[0])): return
    W.right(W.AWAY); spot(); G.mirrored_hold(); time.sleep(0.5); s = evp.fresh_state(); b = S.look(); G.picture(folder, "aside")
    P.check(s.get("gunname") == "LEMI" and (s.get("mag") or 0) % 10 == 0 and b[0] == 1, "draw: in the right hand '%s', its magazine's state %s, the spare has %d" % (s.get("gunname"), s.get("mag"), b[0]))
    S.pull(); c = S.look(); S.pull(); d = S.look(); S.pull(also="rt"); e = S.look()
    P.check(c[0] == 0 and c[2] == b[2] + 1 and d[2] == c[2] and d[3] == c[3] + 1 and e[1] == b[1] - 1, "fire: the spare %d -> %d, shots %d, then clicks %d; the LEMI %d -> %d" % (b[0], c[0], c[2] - b[2], d[3] - c[3], b[1], e[1]))
    G.press(); time.sleep(0.5); print("      " + G.press()); spot(); G.mirrored_hold(); W.right(W.AWAY); st = W.mag_state(); f = S.look(); G.picture(folder, "again")
    P.check(st == 4 and f[0] == 0, "away: out again, the magazine's state %d (4 = out), rounds %d" % (st, f[0]))
    W.right(W.POUCH, 0.8); R.pup("set", "rg=1"); time.sleep(1.0); W.steer(m, "well", 0.3, lambda s: s["mag_w"][:3] if s.get("mag") == 2 else None); time.sleep(1.5); s = evp.fresh_state()
    P.check((s.get("mag") or 0) % 10 == 0 and (s.get("rack") or {}).get("due"), "pouch: the magazine's state %s, a rack due: %s, rounds %d" % (s.get("mag"), (s.get("rack") or {}).get("due"), S.look()[0]))
    R.pup("set", "rg=0"); W.right(W.AWAY); spot(); G.press()

if __name__ == "__main__":
    atexit.register(M.put_learned_back, M.keep_learned())
    try: main(sys.argv[1] if len(sys.argv) > 1 else None)
    finally: R.pup("set", "lg=0", "rg=0", "lt=0", "rt=0"); R.pup("hold", "village")
    print("PASS" if not P.bad else "FAIL: %d of the checks" % len(P.bad)); sys.exit(1 if P.bad else 0)
