"""sparescene.py -- RE8-273 (2026-12-30): THE SPARE WHILE THE GAME MOVES THE HANDS, by the robot. Half a minute.
    python sparescene.py [picture folder]
The M1911 is the spare, the LEMI in the right hand. "The game moves the hands" is said by q_scene.lua (no real scene plays):
  hides    the spare is not drawn, it stays out, the LEMI's own drawing is left alone
  quiet    LT: no shot, no click
  back     the hands are the player's again: drawn, still the spare; LT fires
  away     put away while hidden and taken out again: drawn
Needs what secondgun.py needs.
"""
import os, sys, time
HERE = os.path.dirname(os.path.abspath(__file__)); sys.path.insert(0, HERE)
import evp, playround as P, probe, rackround as R, secondgun as G, spareshot as S
TEXT = open(os.path.join(HERE, "q_scene.lua"), encoding="utf-8").read()
def scene(how="look"):
    l = [x for x in probe.run(TEXT.replace('"look" --[[HOW]]', '"%s"' % how)).split("\n") if x.startswith("SCENE")][-1]; w = l.split(" drawn ")[1]
    return "M1911=true" in w, "LEMI=true" in w, l
def main(folder):
    if G.spare().get("out"): G.press()
    if not P.gun(G.M1911, 4.0): return
    R.load(0); print("      the M1911 loaded: " + R.load(4) + ", out of its holster: " + G.unslot(G.M1911))
    if not P.gun(G.LEMI, 3.0): return
    print("      " + G.press()); G.mirrored_hold(); a = S.look(); m, l, t = scene()
    if not P.check(m and l and G.spare().get("out"), "before it: " + t): return
    scene("on"); time.sleep(0.8); m, l, t = scene(); G.picture(folder, "scene"); P.check(not m and l and G.spare().get("out") is True, "hides: %s, still out: %s" % (t, G.spare().get("out")))
    S.pull(); b = S.look(); P.check(b[0] == a[0] and b[2] == a[2] and b[3] == a[3], "quiet: LT: rounds %d -> %d, shots %d, clicks %d" % (a[0], b[0], b[2] - a[2], b[3] - a[3]))
    scene("off"); time.sleep(0.8); m, l, t = scene(); G.picture(folder, "after"); P.check(m and l and G.spare().get("out") is True, "back: " + t)
    G.mirrored_hold(); S.pull(); c = S.look(); P.check(c[0] == b[0] - 1 and c[2] == b[2] + 1, "back: LT: rounds %d -> %d" % (b[0], c[0]))
    G.press(); G.press(); G.mirrored_hold(); m, l, t = scene(); P.check(m and G.spare().get("out") is True, "away and out again: " + t); G.press()
if __name__ == "__main__":
    try: main(sys.argv[1] if len(sys.argv) > 1 else None)
    finally: scene("off"); R.pup("set", "lt=0", "lg=0"); R.pup("hold", "village")
    print("PASS" if not P.bad else "FAIL: %d of the checks" % len(P.bad)); sys.exit(1 if P.bad else 0)
