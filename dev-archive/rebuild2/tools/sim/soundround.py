"""soundround.py -- RE8-226 (2026-12-25): WHICH HANDLING SOUNDS PLAY, AND DO THE GAME'S OWN GO QUIET? Runs another robot test
(a shot, a dry pull, the pump or bolt by hand, a magazine) and prints what the mod said about every sound meanwhile.

    python soundround.py pumpround M1897        python soundround.py pumpround F2        python soundround.py rackround LEMI empty
What it cannot tell: how it sounds. "played" = the gun's own sound box knows that sound and was asked for it.
"""
import os, subprocess, sys
HERE = os.path.dirname(os.path.abspath(__file__)); sys.path.insert(0, HERE)
import playround as P

if __name__ == "__main__":
    if len(sys.argv) < 2: sys.exit(__doc__)
    n0 = P.log_len()
    r = subprocess.run([sys.executable, "-B", os.path.join(HERE, sys.argv[1] + ".py")] + sys.argv[2:], capture_output=True, text=True, errors="replace")
    print("\n".join(l[:200] for l in r.stdout.splitlines()[-4:]))
    words = P.log_since(n0, "gunsounds: the", "gunfoley: the", "dryclick:", ": a shot: its ")
    for l in words: print("   log: " + l[:200])
    print("sounds asked for %d, not known by the gun %d, the game's own kept quiet %d time(s), empty clicks %d" % (
        sum("gunsounds: the" in l for l in words), sum("NOT KNOW" in l or "NO SOUND BOX" in l for l in words), sum("kept quiet" in l for l in words), sum("click (" in l for l in words)))
