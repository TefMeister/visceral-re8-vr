"""dryround.py -- RE8-226 (2026-12-30): THE EMPTY CLICK OF THE GUN IN THE RIGHT HAND, by the robot. 20 seconds.
    python dryround.py
The LEMI emptied: RT = one click by the mod's word, no shot; the left trigger beside it, with no spare out: nothing. Two rounds in it: RT = a shot, no click.
Needs Village in play on the pretend headset, puppet.py run, evp.py run, probe.py in.
"""
import atexit, os, sys, time
HERE = os.path.dirname(os.path.abspath(__file__)); sys.path.insert(0, HERE)
import evp, maground as M, playround as P, rackround as R, secondgun as G
def rounds(): return int(G.guns()["LEMI"]["rounds"])
def pull(which):
    n0 = P.log_len(); R.pup("set", which + "=1"); time.sleep(0.4); R.pup("set", which + "=0"); time.sleep(0.9); return P.log_since(n0, "dryclick: the")
if __name__ == "__main__":
    atexit.register(M.put_learned_back, M.keep_learned())
    try:
        if G.spare().get("out"): G.press()
        if P.gun(G.LEMI, 4.0):
            R.load(0); a = rounds(); said = pull("rt"); P.check(a == 0 and len(said) == 1 and "spare" not in said[0], "empty, RT: %d click(s) | %s" % (len(said), " / ".join(l[:120] for l in said)))
            said = pull("lt"); P.check(not said and rounds() == 0, "empty, LT, no spare out: %d click(s)" % len(said))
            R.load(2); a = rounds(); said = pull("rt"); P.check(rounds() == a - 1 and not said, "loaded, RT: rounds %d -> %d, %d click(s)" % (a, rounds(), len(said)))
    finally: R.pup("set", "rt=0", "lt=0"); R.pup("hold", "village")
    print("PASS" if not P.bad else "FAIL: %d of the checks" % len(P.bad)); sys.exit(1 if P.bad else 0)
