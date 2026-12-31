"""leftyload.py -- RE8-274 (2026-12-31): THE LEFT-HANDED PROFILE OVER A GUN CHANGE AND A LOADED SAVE, by the robot. About a minute and a half.
    python leftyload.py
  other    the F2 (a bolt: not a gun of the first form) stays in the RIGHT hand and RT is its trigger (a dry click: its bolt is due after the loading), LT is not; handed.txt on "left"
  back     the LEMI after it hangs on the left hand again, LT fires it
  save     Restart from the pause menu (restart_save.py) with the gun on the left: after the load it hangs there again, as far from the wrist, LT fires, RT does not
Nothing is written over a save. Needs what leftyround.py needs.
"""
import atexit, os, subprocess, sys, time
HERE = os.path.dirname(os.path.abspath(__file__)); sys.path.insert(0, HERE)
import evp, leftyround as L, maground as M, playround as P, rackround as R, secondgun as G

F2 = L.NAMES["F2"]
def fires(which, item_rounds=None):
    a = L.probe_rounds(); L.pull(which); b = L.probe_rounds(); time.sleep(0.6); return a, b
def main():
    if G.spare().get("out"): G.press()
    if not P.gun(G.LEMI, 4.0): return
    R.load(5); time.sleep(1.0); L.say("left"); h = L.wait_hung(True); G.mirrored_hold(); s = evp.fresh_state(); d0 = L.away(s, "lhand_w")
    if not P.check(h.get("hung") is True, "the LEMI hangs on the left hand, %.1f cm: %s" % (d0, h)): return
    if P.gun(F2, 5.0):
        R.load(3); time.sleep(1.0); h = L.wait_hung(False); s = evp.fresh_state(); n0 = P.log_len(); L.pull("lt"); left = P.log_since(n0, "dryclick:", "kick:"); n0 = P.log_len(); L.pull("rt"); right = P.log_since(n0, "dryclick:", "kick:")
        P.check(h.get("hung") is False and L.away(s, "rhand_w") < 25 and not left and right, "other: the F2, its bolt due: hung %s ('%s'), %.1f cm from the right wrist, LT: %s, RT: %s" % (h.get("hung"), h.get("why"), L.away(s, "rhand_w"), left[:1] or "nothing", [l[:70] for l in right[:1]]))
    if not P.gun(G.LEMI, 5.0): return
    h = L.wait_hung(True); G.mirrored_hold(); s = evp.fresh_state(); a, b = fires("lt")
    P.check(h.get("hung") is True and abs(L.away(s, "lhand_w") - d0) < 1.0 and b == a - 1, "back: the LEMI: hung %s, %.1f cm from the left wrist, LT %d -> %d" % (h.get("hung"), L.away(s, "lhand_w"), a, b)); n0 = P.log_len()
    r = subprocess.run([sys.executable, "-B", os.path.join(HERE, "restart_save.py")], capture_output=True, text=True); print("      load: " + (r.stdout.strip().split("\n") or [""])[-1][:160])
    if not P.check(r.returncode == 0, "the save was loaded (restart_save.py %d)" % r.returncode): return
    h = L.wait_hung(True, 40.0); G.mirrored_hold(); s = evp.fresh_state(); a, b = fires("lt"); c, d = fires("rt"); said = P.log_since(n0, "handed:")
    P.check(h.get("hung") is True and abs(L.away(s, "lhand_w") - d0) < 1.0 and b == a - 1 and d == c, "save: hung %s ('%s'), %.1f cm from the left wrist, LT %d -> %d, RT %d -> %d | %s" % (h.get("hung"), h.get("why"), L.away(s, "lhand_w"), a, b, c, d, " / ".join(l[:100] for l in said[-4:])))
    print("      calls of ours that threw after the load: %s" % ([l[:120] for l in P.log_since(n0, "call resting")][:3] or "none"))   # about 3 at a load is the usual (note 2026-12-31a section 16)

if __name__ == "__main__":
    was = open(L.FILE).read() if os.path.exists(L.FILE) else None
    atexit.register(M.put_learned_back, M.keep_learned())
    try: main()
    finally:
        if was is None:
            if os.path.exists(L.FILE): os.remove(L.FILE)
        else: open(L.FILE, "w").write(was)
        R.pup("set", "lt=0", "rt=0"); R.pup("hold", "village")
    print("PASS" if not P.bad else "FAIL: %d of the checks" % len(P.bad)); sys.exit(1 if P.bad else 0)
