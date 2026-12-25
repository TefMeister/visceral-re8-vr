"""cardcount.py -- RE8-246 (2026-12-25): DOES THE NUMBER ON A CARD FOLLOW THE ROUNDS? The LEMI: B held (the numbers read), three
shots, B held again: the left number three lower, the right one the same. The mod's own words are read, then a picture is taken.
    python cardcount.py <picture folder>
Needs Village in play on the OpenXR Simulator (puppet.py run, robot_boot_slot.sh church-lemi) and evp.py run.
"""
import os, re, sys, time
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import evp, gameshot, playround as T, rackround as R

def numbers(folder, name):
    n0 = T.log_len(); T.right(T.HOLD_R); R.pup("set", "b=1"); time.sleep(1.0); gameshot.grab()[0].save(os.path.join(folder, name + ".png")); R.pup("set", "b=0"); time.sleep(0.8)
    l = " | ".join(T.log_since(n0, "cardnums:")); m = re.search(r"\(LEMI\) (\d+) \+ (\d+)", l); print("      " + l[:220]); return (int(m[1]), int(m[2])) if m else None

if __name__ == "__main__":
    folder = sys.argv[1]; os.makedirs(folder, exist_ok=True); T.gun(97158149); R.pup("hold", "village"); time.sleep(1.0)
    try:
        a = numbers(folder, "count-before"); R.pup("hold", "village"); time.sleep(0.6)
        for _ in range(3): R.pup("tap", "rt", "0.15"); time.sleep(0.7)
        b = numbers(folder, "count-after")
        T.check(bool(a and b) and b == (a[0] - 3, a[1]), "three shots: %s, then %s" % (a, b))
    finally: R.pup("set", "b=0", "rt=0"); R.pup("hold", "village")
