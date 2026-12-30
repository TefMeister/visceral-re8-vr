"""spareshot.py -- RE8-273 (2026-12-30): THE LEFT TRIGGER FIRES THE SPARE, by the robot. Under a minute.
    python spareshot.py [picture folder] [lemi]     lemi = the LEMI is the spare, the M1911 in the right hand
The M1911 gets 6 rounds and becomes the spare; it is taken out beside the LEMI in the right hand:
  one      a short pull: one shot, one round; the other gun's rounds stay
  both     LT and RT together, short: one round out of each gun
  held     LT held 0.4 s: the M1911 fires on (two rounds), the LEMI does not (one): the game's own rule for each gun
  last     pulls until it is empty: the slide stays back
  dry      a pull on the empty gun: a click, no shot
  place    every shot was made inside the gun's own update, none broke off (then the LEMI has its flash and smoke)
  kick     the hand was kicked once per pull that fired (two shots of one pull run into one kick)
Needs Village in play on the OpenXR Simulator (puppet.py run, robot_boot_slot.sh church-lemi, probe.py in) and evp.py run; the app closed.
"""
import atexit, os, sys, time
HERE = os.path.dirname(os.path.abspath(__file__)); sys.path.insert(0, HERE)
import evp, maground as M, playround as P, rackround as R, secondgun as G

SPARE, MAIN = ((G.LEMI, "LEMI"), (G.M1911, "M1911")) if "lemi" in sys.argv[1:] else ((G.M1911, "M1911"), (G.LEMI, "LEMI"))

def look():
    g = G.guns(); s = evp.fresh_state(0.3).get("sparefire") or {}
    return int(g[SPARE[1]]["rounds"]), int(g[MAIN[1]]["rounds"]), s.get("shots", 0), s.get("dry", 0), s.get("open")
def pull(held=0.12, also=""):
    R.pup("set", "lt=1", *([also + "=1"] if also else [])); time.sleep(held); R.pup("set", "lt=0", *([also + "=0"] if also else [])); time.sleep(0.9)

def main(folder):
    if G.spare().get("out"): G.press()
    if not P.gun(SPARE[0], 5.0): return
    R.load(0); print("      the %s loaded: %s, out of its holster: %s" % (SPARE[1], R.load(6), G.unslot(SPARE[0])))
    if not P.gun(MAIN[0], 5.0): return
    if SPARE[0] == G.LEMI: R.load(0); print("      the %s loaded: %s" % (MAIN[1], R.load(4)))
    print("      " + G.press()); G.mirrored_hold(); n0 = P.log_len(); a = look(); f0 = evp.fresh_state(0.3).get("sparefire") or {}
    if not P.check(G.spare().get("out") is True and a[0] == 6, "the spare is out with %d rounds, the other has %d" % a[:2]): return
    R.pup("set", "lt=1"); time.sleep(0.12); R.pup("set", "lt=0"); time.sleep(0.9); b = look()
    P.check(b[0] == a[0] - 1 and b[1] == a[1] and b[2] == a[2] + 1, "one: a short pull: the spare %d -> %d, the other %d -> %d, shots %d" % (a[0], b[0], a[1], b[1], b[2] - a[2]))
    pull(also="rt"); c = look(); P.check(c[0] == b[0] - 1 and c[1] == b[1] - 1, "both: LT and RT together: the spare %d -> %d, the other %d -> %d" % (b[0], c[0], b[1], c[1]))
    want = 1 if SPARE[0] == G.LEMI else 2; pull(0.4); h = look(); P.check(c[0] - h[0] == want, "held: LT 0.4 s: the spare %d -> %d (%d wanted)" % (c[0], h[0], want))
    pulls = 3
    while look()[0] > 0 and pulls < 9: pull(); pulls += 1
    d = look(); G.picture(folder, "empty"); P.check(d[0] == 0 and d[2] == a[2] + 6 and d[4] == 1, "last: rounds %d, shots %d in %d pulls, the slide back: %s" % (d[0], d[2] - a[2], pulls, d[4] == 1))
    pull(); e = look(); P.check(e[3] == d[3] + 1 and e[2] == d[2] and e[1] == d[1], "dry: clicks %d, shots %d, the other still %d" % (e[3] - d[3], e[2] - d[2], e[1]))
    f = evp.fresh_state(0.3).get("sparefire") or {}; P.check(f.get("inside", 0) - f0.get("inside", 0) == 6 and f.get("at_gate") == f0.get("at_gate") and f.get("failed") == f0.get("failed"), "place: %s, before it %s" % (f, f0))
    k = P.log_since(n0, "kick:"); own = [l for l in k if "the spare" in l]
    P.check(len(own) == pulls and len(k) - len(own) == 1, "kick: %d for the spare in %d pulls, %d for the right hand | %s" % (len(own), pulls, len(k) - len(own), " / ".join(l[:110] for l in k[:3])))
    s = P.log_since(n0, "accuracy:"); print("      spread: " + " / ".join(l[:150] for l in s[:4])); print("      " + " / ".join(l[:110] for l in P.log_since(n0, "sparefire:")[:3]))
    G.press()
    if SPARE[0] == G.LEMI: P.gun(G.LEMI, 2.5); print("      the LEMI back in its holster: " + G.reslot(G.LEMI))

if __name__ == "__main__":
    atexit.register(M.put_learned_back, M.keep_learned())
    try: main(next((x for x in sys.argv[1:] if x != "lemi"), None))
    finally: R.pup("set", "lt=0", "rt=0"); R.pup("hold", "village")
    print("PASS" if not P.bad else "FAIL: %d of the checks" % len(P.bad)); sys.exit(1 if P.bad else 0)
