"""throwround.py -- RE8-293 (2026-12-26): THE MAGAZINE THROWN AWAY LEAVES WITH THE HAND'S SPEED, by the robot's own left hand.
On the LEMI, twice:
  still   the magazine taken out (the palm under it, LG, B, pulled down), held still beside the gun, LG up:
          EXPECTED no throw counted, it lies within 25 cm (sideways) of where the hand let go.
  thrown  the same, then the hand swung 70 cm to the left in 0.45 s and LG let go in the middle of the swing:
          EXPECTED one throw counted (floormag.throws + 1), a speed over 0.5 m/s, and it lies further than 40 cm from where
          the hand let go, on the swing's side.
    python throwround.py
Needs Village in play on the OpenXR Simulator (puppet.py run, robot_boot_slot.sh) and evp.py run; the app closed.
The learned-hold files are put back as they were (maground.keep_learned).
"""
import atexit, math, os, subprocess, sys, time
sys.argv, ARGS = sys.argv[:1], sys.argv[1:]
import evp, maground as M, playround as P
R = P.R
bad = 0

def check(ok, say):
    global bad
    if not ok: bad += 1
    print(("ok    " if ok else "FAIL  ") + say, flush=True)

def flat(a, b): return math.hypot(a[0] - b[0], a[2] - b[2])

def fm(): return evp.fresh_state(0.4).get("floormag") or {}

def take_out(m):
    s = evp.fresh_state()
    if s.get("mag") != 0:      # a fresh one in first
        R.pup("hold", "village"); time.sleep(1.0); R.glide([-0.20, 1.08, -0.02]); R.pup("set", "lg=1"); time.sleep(0.9); P.into_well(m); R.pup("set", "lg=0"); R.pup("hold", "village"); time.sleep(1.0)
    ok, hand = P.dock_mag(m)
    if not ok: return None
    R.pup("tap", "b", "0.12"); time.sleep(0.7)
    for _ in range(5): hand[1] -= 0.06; R.glide(hand, 0.2)
    return hand if evp.fresh_state().get("mag") == 2 else None

def one(m, thrown):
    hand = take_out(m)
    check(hand is not None, "%s: the magazine is out and in the left hand" % ("thrown" if thrown else "still"))
    if hand is None: R.pup("set", "lg=0"); return
    hand = [hand[0] - 0.10, hand[1] + 0.15, hand[2]]; R.glide(hand, 0.5); time.sleep(0.5)
    f0 = fm()
    if thrown:
        to = [hand[0] - 0.70, hand[1], hand[2]]
        g = subprocess.Popen([sys.executable, os.path.join(P.R.HERE if hasattr(P.R, "HERE") else os.path.dirname(os.path.abspath(__file__)), "puppet.py"), "glide", "left", "%.4f,%.4f,%.4f" % tuple(to), "0.45"], stdout=subprocess.DEVNULL)
        time.sleep(0.22)
        at = evp.state().get("lhand_w", [0, 0, 0])[:3]
        R.pup("set", "lg=0"); g.wait()
    else:
        at = evp.fresh_state()["lhand_w"][:3]
        R.pup("set", "lg=0")
    time.sleep(3.0)
    f1 = fm(); s = evp.fresh_state()
    v = f1.get("throw_v") or [0, 0, 0]; speed = math.sqrt(sum(x * x for x in v))
    lies = flat(f1.get("at") or at, at)
    print("      floormag before %s  after %s; magazine state %s" % ({k: f0.get(k) for k in ("n", "landed", "throws")}, {k: f1.get(k) for k in ("n", "landed", "throws", "throw_v", "at")}, s.get("mag")), flush=True)
    check(f1.get("landed", 0) > f0.get("landed", 0) or f1.get("n", 0) > f0.get("n", 0), "it came to lie on the floor")
    if thrown:
        check(f1.get("throws", 0) == f0.get("throws", 0) + 1, "one throw counted")
        check(speed > 0.5, "it left the hand at %.1f m/s" % speed)
        check(lies > 0.40, "it lies %.0f cm from where the hand let go (more than 40)" % (lies * 100))
    else:
        check(f1.get("throws", 0) == f0.get("throws", 0), "no throw counted (the hand was still)")
        check(lies < 0.25, "it lies %.0f cm from where the hand let go (under 25)" % (lies * 100))
    R.pup("hold", "village"); time.sleep(1.0)

if __name__ == "__main__":
    atexit.register(M.put_learned_back, M.keep_learned())
    P.gun(97158149); m = R.hand_map(); R.pup("hold", "village"); time.sleep(1.5)
    one(m, False)
    one(m, True)
    # leave a magazine in for the next test
    R.glide([-0.20, 1.08, -0.02]); R.pup("set", "lg=1"); time.sleep(0.9); P.into_well(m); R.pup("set", "lg=0"); R.pup("hold", "village"); time.sleep(1.0)
    print("PASS" if bad == 0 else "FAIL: %d of the checks" % bad)
