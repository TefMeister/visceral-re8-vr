"""saveround.py -- RE8-223, the save-and-load case (2026-12-25): SAVE WITH A RACK DUE, LOAD, COUNT.
    python potround.py due                  first: the M1911 in hand, its magazine in, not racked
    python saveround.py save [folder]       A at the typewriter, the SECOND row (it must be empty: look at the picture), A, X; pictures
    python restart_save.py                  loads the newest save = that one
    python potround.py count                the sums must be those `save` printed
    python rackdue.py after
The robot's start copies the whole save folder away first; put it back after the game is closed (savelib.py).
Needs the church save (the player stands at the typewriter), puppet.py run, evp.py run, probe.py in.
"""
import os, sys, time
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import evp, gameshot, probe, potround as T, rackround as R

SCREENS = 'return tostring(sdk.get_managed_singleton("app.GUIManager"):get_field("exclusiveArrayLastIndex"))'
def screens(): return probe.run(SCREENS, 5).split()[-1]
def shot(folder, name):
    if folder: os.makedirs(folder, exist_ok=True); gameshot.grab()[0].save(os.path.join(folder, name + ".png"))

def save(folder):
    T.count("before the save"); print("rack:", evp.fresh_state().get("rack"))
    R.pup("tap", "a", "0.12"); time.sleep(2.5); shot(folder, "1-list")
    if screens() == "0": print("STOPPED: the typewriter's list did not open"); return 1
    R.pup("set", "lstick=0,-1"); time.sleep(0.05); R.pup("set", "lstick=0,0"); time.sleep(1.5); shot(folder, "2-second-row")
    R.pup("tap", "a", "0.12"); time.sleep(3.5); shot(folder, "3-saved")
    for _ in range(3):
        if screens() == "0": break
        R.pup("tap", "x", "0.12"); time.sleep(1.8)
    shot(folder, "4-closed"); print("screens open:", screens()); T.count("after the save"); print("rack:", evp.fresh_state().get("rack")); return 0

if __name__ == "__main__":
    if len(sys.argv) < 2 or sys.argv[1] != "save": print(__doc__); sys.exit()
    sys.exit(save(sys.argv[2] if len(sys.argv) > 2 else None))
