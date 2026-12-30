"""restart_save.py -- 2026-12-23: LOAD THE LAST SAVE FROM PLAY BY THE ROBOT, about 15 s instead of a new start (100 s).
Pause menu (menu) -> Restart (lit first) -> "Restart from previous save?" No is lit -> up -> Yes CHECKED LIT by the picture
-> A -> the chapter card -> A. It loads the newest save (after robot_boot_slot.sh church-lemi: the church, the LEMI).
Nothing is written over a save by this. Stops with exit 1 and presses nothing more when a screen is not as expected.
    python restart_save.py
Needs puppet.py run and the game in play on the OpenXR Simulator.
"""
import os, subprocess, sys, time
HERE = os.path.dirname(os.path.abspath(__file__)); sys.path.insert(0, HERE)
import evp, gameshot, rackround as R

def level(box):   # the mean brightness of a part of the 960 x 710 picture
    im = gameshot.grab()[0].convert("L").resize((960, 710)).crop(box); h = im.histogram()
    return sum(i * n for i, n in enumerate(h)) / max(1, sum(h))
YES, NO = (426, 361, 556, 377), (426, 376, 556, 392)      # the frames' left ends of the two answers [measured 2026-12-23]
def here(n=b"player is here"):
    with open(R.LOG, "rb") as f: return sum(1 for l in f if n in l)

def main():
    n0 = here()
    # 2026-12-30: the pause menu had not opened once, and the A meant for it opened the typewriter's save screen: one more A would have saved over
    # the save. So: is the game paused by a screen now (the mod's own word: it no longer manages the buttons)? If not, once more, then stop.
    for _ in range(2):
        R.pup("tap", "menu", "0.12"); time.sleep(2.0)
        if not evp.fresh_state()["bbutton"]["managing"]: break
    else: print("STOPPED: the pause menu does not open; nothing else was pressed"); return 1
    R.pup("tap", "a", "0.12"); time.sleep(2.0)
    y, n = level(YES), level(NO)
    if not n > y: print("STOPPED: not the question with No lit (yes %.1f no %.1f)" % (y, n)); return 1
    R.pup("set", "lstick=0,1"); time.sleep(0.05); R.pup("set", "lstick=0,0"); time.sleep(1.5)
    y, n = level(YES), level(NO)
    if not y > n: print("STOPPED: Yes is not lit (yes %.1f no %.1f)" % (y, n)); return 1
    R.pup("tap", "a", "0.12")
    end = time.time() + 60
    while time.time() < end and here() == n0: time.sleep(0.5)
    time.sleep(5.0); R.pup("tap", "a", "0.12")            # the chapter card
    end = time.time() + 15
    while time.time() < end and not evp.fresh_state().get("gun"): time.sleep(0.5)
    print("loaded: gun", evp.fresh_state().get("gun")); return 0

if __name__ == "__main__": sys.exit(main())
