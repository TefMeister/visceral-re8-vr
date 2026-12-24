"""caseround.py -- RE8-254 (2026-12-24): THE SPENT CASE LEAVES AT THE PUMP THAT FOLLOWS THE SHOT, HOWEVER QUICK. By the robot's hands.
The gun named is put in the hand and filled by the game's own dry-pull reload. Then, each time counting the mod's own lines
("... fired ...: its pump is due" / "the spent case is thrown now"):
  1. quick:  the left hand is on the pump already; RT, and the pump goes back about 0.3 s later.  EXPECTED: one case.
  2. away:   RT, the LEMI into the hand, the gun back into the hand, the pump.                    EXPECTED: one case.
  3. last:   shot and pumped until the gun is empty; the pump after the LAST round.                EXPECTED: one case.
  4. again:  the pump once more with nothing fired.                                              EXPECTED: no case.
    python caseround.py [M1897|W870]
Needs Village in play on the OpenXR Simulator (puppet.py run, robot_boot_slot.sh) and evp.py run; the app closed.
"""
import atexit, os, re, sys, time
HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
import evp, maground as M, rackround as R, pumpround as P

LEMI = 97158149
STAMP = re.compile(r"(\d\d):(\d\d):(\d\d[.,]\d+)")

def say_gun(item):
    d = evp.load(); M.say(cmd="gun:%d" % item, cmd_seq=int(d.get("cmd_seq", 0)) + 1, puppet=0, lg=0, zone="", pose=None)
    R.pup("hold", "village"); time.sleep(6)

def loaded(): return (evp.fresh_state().get("shells") or {}).get("loaded")
def cases(n0): return len(P.lines(n0, "spent case is thrown now"))
def log_len(): return sum(1 for _ in open(R.LOG, "rb"))

def when(n0, *words):
    """the log's own clock (s) of the last line with one of the words"""
    t = None
    with open(R.LOG, "rb") as f:
        for i, l in enumerate(f):
            if i >= n0 and any(w.encode() in l for w in words):
                m = STAMP.search(l.decode("utf-8", "replace"))
                if m: t = int(m.group(1)) * 3600 + int(m.group(2)) * 60 + float(m.group(3).replace(",", "."))
    return t

class Pump:
    """the left hand on the pump: dock(), back(), forward(), off()"""
    def __init__(self, m, row): self.m, self.row = m, row
    def dock(self):
        zr, _ = R.zone_room(self.m, self.row); hand = list(zr); R.glide(hand, 0.8)
        for _ in range(10):
            s = evp.fresh_state(); z = next(z for z in s["zones"] if z["id"] == self.row)
            if evp.dist(s["lhand_w"][:3], z["w"]) < z["r"] * 0.5: break
            hr, zz = evp.to_room(self.m, s["lhand_w"][:3]), evp.to_room(self.m, z["w"])
            hand = [hand[k] + 1.6 * (zz[k] - hr[k]) for k in range(3)]; R.glide(hand, 0.5)
        R.pup("set", "lg=1"); time.sleep(0.7)
        s = evp.fresh_state(); g = s["gun_w"]; zw = next(z for z in s["zones"] if z["id"] == self.row)["w"]
        d = R.qrot(g[3:7], [0, 0, -0.04]); a = evp.to_room(self.m, zw); b = evp.to_room(self.m, [zw[i] + d[i] for i in range(3)])
        self.hand, self.step = hand, [b[k] - a[k] for k in range(3)]
    def back(self, quick=False):
        R.pup("set", "lt=1"); time.sleep(0.05 if quick else 0.5)
        if quick: R.pup("glide", "left", "%.4f,%.4f,%.4f" % tuple(self.hand[k] + 6 * self.step[k] for k in range(3)), "0.15"); time.sleep(0.6)
        else:
            for n in range(1, 7):
                R.glide([self.hand[k] + n * self.step[k] for k in range(3)], 0.4)
                if ((evp.fresh_state().get("part") or {}).get("p") or 0) >= 0.95: break
    def forward(self): R.glide(self.hand, 0.4); R.pup("set", "lt=0"); time.sleep(0.6)
    def off(self): R.pup("set", "lt=0"); R.pup("set", "lg=0"); time.sleep(0.6); R.pup("hold", "village"); time.sleep(1.0)

if __name__ == "__main__":
    atexit.register(M.put_learned_back, M.keep_learned())
    item, _ = P.GUNS[(sys.argv[1] if len(sys.argv) > 1 else "M1897").lower()]
    say_gun(item); m = R.hand_map(); R.pup("hold", "village"); time.sleep(1.5)
    s = evp.fresh_state(); row = ((s.get("partmoves") or [{}])[0]).get("row")
    if row is None: sys.exit("no pump row")
    if loaded() == 0:
        R.pup("tap", "rt", "0.3")
        for _ in range(20):
            n = loaded(); time.sleep(1.0)
            if n and n == loaded(): break
    pump, bad = Pump(m, row), []
    def check(say, n0, want):
        got = cases(n0); print("%s: %d case(s) thrown (expected %d), %s left in the gun" % (say, got, want, loaded()), flush=True)
        if got != want: bad.append(say)
    pump.dock()
    if (evp.fresh_state().get("rack") or {}).get("pump"): pump.back(); pump.forward()     # due from an earlier run
    n0 = log_len(); R.pup("tap", "rt", "0.1"); pump.back(quick=True)
    a, b = when(n0, ": a shot: its "), when(n0, "spent case is thrown now")
    print("   the case left %s s after the shot" % ("%.2f" % (b - a) if a and b else "?")); check("1 quick", n0, 1); pump.forward(); pump.off()
    n0 = log_len(); R.pup("tap", "rt", "0.2"); time.sleep(0.8); say_gun(LEMI); say_gun(item); pump.dock(); pump.back(); check("2 put away in between", n0, 1); pump.forward()
    for _ in range(12):
        if (loaded() or 0) <= 1: break
        n0 = log_len(); R.pup("tap", "rt", "0.2"); time.sleep(0.9); pump.back(); pump.forward()
        if cases(n0) != 1: bad.append("a shot on the way with %d cases" % cases(n0))
    n0 = log_len(); R.pup("tap", "rt", "0.2"); time.sleep(1.0); print("   the last round fired,", loaded(), "left"); pump.back(); check("3 the last round", n0, 1); pump.forward()
    n0 = log_len(); pump.back(); check("4 nothing fired", n0, 0); pump.forward(); pump.off()
    print("PASS" if not bad else "FAIL: " + "; ".join(bad))
