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
def lit(want_no, secs=4.0):
    """waits until the wanted answer is the lighter one, twice running (2026-12-31: on a busy PC the screen was still fading in when it was read once)"""
    end = time.time() + secs; good = 0
    while True:
        y, n = level(YES), level(NO); good = good + 1 if (n > y if want_no else y > n) else 0
        if good >= 2 or time.time() > end: return good >= 2, y, n
        time.sleep(0.3)
def stopped(why):
    p = os.path.join(HERE, "__pycache__", "restart-stopped.png"); gameshot.grab()[0].save(p); print("STOPPED: " + why + " (picture: __pycache__/restart-stopped.png)"); return 1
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
    ok, y, n = lit(True)
    if not ok: return stopped("not the question with No lit (yes %.1f no %.1f)" % (y, n))
    for held in (0.05, 0.12):      # one step up; not taken (No still lit: the flick fell between two pictures) = once more, a little longer
        R.pup("set", "lstick=0,1"); time.sleep(held); R.pup("set", "lstick=0,0"); time.sleep(1.0); ok, y, n = lit(False, 2.0)
        if ok: break
    if not ok: return stopped("Yes is not lit (yes %.1f no %.1f)" % (y, n))
    R.pup("tap", "a", "0.12")
    end = time.time() + 60
    while time.time() < end and here() == n0: time.sleep(0.5)
    time.sleep(5.0); R.pup("tap", "a", "0.12")            # the chapter card
    end = time.time() + 15
    while time.time() < end and not evp.fresh_state().get("gun"): time.sleep(0.5)
    print("loaded: gun", evp.fresh_state().get("gun")); return 0

if __name__ == "__main__": sys.exit(main())
