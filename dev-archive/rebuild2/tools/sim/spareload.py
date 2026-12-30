"""spareload.py -- RE8-273 (2026-12-30): THE LAST SAVE IS LOADED WITH THE SPARE IN THE LEFT HAND, by the robot. About a minute.
    python spareload.py
The M1911 (given, 3 rounds) is taken out beside the LEMI, one shot fired; then Restart from the pause menu (restart_save.py):
  gone     after the load the left hand is empty by the mod's word and nothing hangs on the hand
  save     the save has no M1911, so the spare holster is empty (the LEMI is in the hand)
  again    the M1911 given again and out of its holster: LG takes it out, LT fires it
Nothing is written over a save. Needs what secondgun.py needs; start robot_boot_slot.sh church-lemi.
"""
import atexit, os, subprocess, sys, time
HERE = os.path.dirname(os.path.abspath(__file__)); sys.path.insert(0, HERE)
import evp, maground as M, playround as P, rackround as R, secondgun as G, spareshot as S

def out():
    if G.spare().get("out"): return "was out"
    return G.press()
def main():
    if not P.gun(G.M1911, 4.0): return
    print("      the M1911 loaded: " + R.load(3) + ", out of its holster: " + G.unslot(G.M1911))
    if not P.gun(G.LEMI, 3.0): return
    print("      " + out()); a = S.look(); S.pull(); b = S.look()
    P.check(G.spare().get("out") is True and b[0] == a[0] - 1, "before the load: out %s, rounds %d -> %d" % (G.spare().get("out"), a[0], b[0])); n0 = P.log_len()
    r = subprocess.run([sys.executable, "-B", os.path.join(HERE, "restart_save.py")], capture_output=True, text=True); print("      load: " + (r.stdout.strip().split("\n") or [""])[-1][:160])
    if not P.check(r.returncode == 0, "the save was loaded (restart_save.py %d)" % r.returncode): return
    time.sleep(2.0); s = G.spare(); said = [l for l in P.log_since(n0, "spare:")]
    P.check(s.get("out") is False, "gone: out %s | %s" % (s.get("out"), " / ".join(l[:110] for l in said[:4])))
    print("      the guns after the load: " + str({k: (v.get("carried"), v.get("rounds")) for k, v in G.guns().items()}) + ", the spare holster: '%s'" % s.get("gun"))
    if not P.gun(G.M1911, 4.0): return
    print("      the M1911 loaded: " + R.load(2) + ", out of its holster: " + G.unslot(G.M1911))
    if not P.gun(G.LEMI, 3.0): return
    said = out(); a = S.look(); S.pull(); b = S.look()
    P.check(G.spare().get("out") is True and b[0] == a[0] - 1 and b[1] == a[1], "again: out %s, rounds %d -> %d, the LEMI %d -> %d | %s" % (G.spare().get("out"), a[0], b[0], a[1], b[1], said[:160])); G.press()

if __name__ == "__main__":
    atexit.register(M.put_learned_back, M.keep_learned())
    try: main()
    finally: R.pup("set", "lt=0", "rt=0"); R.pup("hold", "village")
    print("PASS" if not P.bad else "FAIL: %d of the checks" % len(P.bad)); sys.exit(1 if P.bad else 0)
