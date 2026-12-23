"""bnotashot.py -- F-534 (RE8-247, 2026-12-23): B ON A GUN WHOSE SHOTS MAKE A BOLT OR PUMP DUE IS NOT A SHOT. The F2 must be in
hand with 2 rounds or more and nothing due. B drops the magazine (one round stays in the chamber). EXPECTED: no "a shot:"
line in the log and nothing due. Until b308 the drop from 2 to 1 was taken for a shot.
    python bnotashot.py
Needs Village in play on the OpenXR Simulator (puppet.py run) and evp.py run; the app closed.
"""
import os, sys, time
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import evp, rackround as R

def lines(n0):
    with open(R.LOG, "rb") as f: rows = [l.decode("utf-8", "replace") for l in list(f)[n0:]]
    return [l.split("[visceral-re8] ")[-1].strip() for l in rows if "rack:" in l or "reload:" in l]

R.pup("hold", "village"); time.sleep(1.0)
n0 = sum(1 for _ in open(R.LOG, "rb")); a = evp.fresh_state()
print("before: gun", a["gun"], "mag", a["mag"], "rack", a["rack"])
R.pup("tap", "b", "0.12"); time.sleep(2.5); b = evp.fresh_state(); rows = lines(n0)
print("after B: mag", b["mag"], "rack", b["rack"])
for l in rows: print("   log:", l[:200])
left = [l for l in rows if "the magazine leaves with" in l]
ok = a["rack"]["due"] is False and not a["rack"].get("pump") and left and not any("a shot:" in l for l in rows) and not b["rack"].get("pump")
print("PASS" if ok else "FAIL (or not a valid run: it needs a gun with rounds in and nothing due)")
