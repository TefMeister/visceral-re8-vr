"""maglook.py -- RE8-225 (2026-12-25): A MAGAZINE LOOKS AS FULL AS IT IS. The LEMI's magazine comes out with rounds in it, the
chambered round is shot: its brass must stay (the game alone would hide it, going by the gun's empty count). Then it is dropped
(brass on the floor), a fresh one is brought up (brass before, in the seat and until the rack), racked: the look is the game's again.

    python maglook.py [folder]     pictures into the folder; the mod's own words at the end
Needs Village in play on the OpenXR Simulator (puppet.py run, robot_boot_slot.sh church-lemi) and evp.py run; the app closed.
"""
import atexit, os, sys, time
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import evp, gameshot, maground as M, playround as P, rackround as R

OUT = sys.argv[1] if len(sys.argv) > 1 else None
n = [0]
def look(name):
    s = evp.fresh_state(); n[0] += 1
    if OUT: gameshot.grab()[0].save(os.path.join(OUT, "%02d-%s.png" % (n[0], name.replace(" ", "-"))))
    return s, s.get("magrounds") or {}

ASIDE, UP = [-0.34, 1.20, -0.28], [-0.24, 1.58, -0.34]      # round the gun (straight up it slides into the grip), then before the eyes
def hold_up(name): R.glide(ASIDE, 0.4); R.glide(UP, 0.5); look(name)

def main():
    if OUT: os.makedirs(OUT, exist_ok=True)
    atexit.register(M.put_learned_back, M.keep_learned()); n0 = P.log_len()
    R.pup("set", "lg=0", "rg=0", "lt=0", "rt=0"); P.gun(97158149, 3.0); m = R.hand_map(); R.pup("hold", "village"); time.sleep(1.2)
    s, g = look("before"); P.check(s.get("mag") == 0 and g.get("look") == -1, "start: the magazine is in, the look is the game's %s" % g)
    ok, hand = P.dock_mag(m); P.check(ok, "the left hand holds the seated magazine")
    R.pup("tap", "b", "0.12"); time.sleep(0.7)
    for _ in range(5): hand[1] -= 0.06; R.glide(hand, 0.2)
    s, g = look("out"); P.check(s.get("mag") == 2 and g.get("out", -1) > 0 and g.get("shown"), "out in the hand with %s round(s): shown %s" % (g.get("out"), g.get("shown")))
    R.pup("tap", "rt", "0.15"); time.sleep(1.2)
    s, g = look("chambered round shot"); P.check(g.get("shown") and g.get("again") == 0, "the chambered round shot: still shown, nobody switched it %s" % g)
    hold_up("held up after the shot"); R.pup("set", "lg=0"); time.sleep(0.25)
    s, g = look("falling"); P.check(g.get("shown") or g.get("look") == -1, "dropped: %s, magazine state %s" % (g, s.get("mag"))); time.sleep(1.0)
    look("on the floor")
    R.glide([-0.20, 1.08, -0.02]); R.pup("set", "lg=1"); time.sleep(0.9)
    s, g = look("fresh from the pouch"); P.check(g.get("look") == 1 and g.get("shown"), "a fresh one in the hand: %s" % g)
    hold_up("a fresh one held up"); R.glide(ASIDE, 0.4); R.glide([-0.10, 1.10, -0.20], 0.4); P.into_well(m); s, g = look("seated"); P.check(s.get("mag") == 0 and g.get("shown"), "seated: magazine state %s, %s, rack due %s" % (s.get("mag"), g, (s.get("rack") or {}).get("due")))
    R.pup("set", "lg=0"); time.sleep(0.5); R.pup("hold", "village"); time.sleep(0.5)
    words = P.log_since(n0, "magrounds:", "gunsounds: the", "dryclick:", "gunfoley:")
    for l in words[:40]: print("      log: " + l[:200])
    P.check(not any("SOMEBODY" in l for l in words), "no 'SOMEBODY switched' in the log")
    print("PASS" if not P.bad else "FAIL: %d of the checks" % len(P.bad))

if __name__ == "__main__":
    try: main()
    finally: R.pup("set", "lg=0", "rg=0", "lt=0", "rt=0"); R.pup("hold", "village")
