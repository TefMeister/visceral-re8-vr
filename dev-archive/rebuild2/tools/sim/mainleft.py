"""mainleft.py -- RE8-274 (2026-12-30): THE TRIAL OF THE LEFT-HANDED PROFILE'S SHORT WAY, by the robot. Half a minute.
    python mainleft.py [picture folder]
The LEMI, the game's own right-hand weapon, is hung on the LEFT hand by the script (q_main_left.lua). Read after it:
  hangs   does it stay there, or does the game put it back? (looked at three times in three seconds)
  fires   RT: does a round go, does the bullet follow the barrel in the left hand?
  back    hung on the right hand again
Needs what secondgun.py needs. The mod does not know about it: its hand poses and zones are still the right hand's.
"""
import os, sys, time
HERE = os.path.dirname(os.path.abspath(__file__)); sys.path.insert(0, HERE)
import evp, playround as P, probe, rackround as R, secondgun as G
TEXT = open(os.path.join(HERE, "q_main_left.lua"), encoding="utf-8").read()
def ask(how): return [l for l in probe.run(TEXT.replace('"look" --[[HOW]]', '"%s"' % how)).strip().split("\n") if " on joint " in l]
def cm(l): return float(l.split("; ")[1].split(" ")[0])
def rounds(l): return int(l.rsplit(" ", 1)[1])
def main(folder):
    if G.spare().get("out"): G.press()
    if not P.gun(G.LEMI, 4.0): return
    G.mirrored_hold()
    for l in ask("left"): print("      " + l)
    seen = []
    for _ in range(3): time.sleep(1.0); seen.append(ask("look")[-1])
    print("      " + seen[-1]); P.check(all("'L_Wep'" in l and cm(l) < 15 for l in seen), "hangs: %s cm from the left hand over three seconds" % [cm(l) for l in seen]); G.picture(folder, "main_left")
    a = rounds(seen[-1]); n0 = P.log_len(); R.pup("set", "rt=1"); time.sleep(0.05); G.picture(folder, "main_left_shot"); R.pup("set", "rt=0"); time.sleep(1.0); l = ask("look")[-1]
    P.check(rounds(l) == a - 1, "fires: rounds %d -> %d, after it %.1f cm from the left hand | %s" % (a, rounds(l), cm(l), " / ".join(x[:140] for x in P.log_since(n0, "accuracy: shot", "kick:")[:3])))
    ask("right"); time.sleep(0.5); l = ask("look")[-1]; P.check("'R_Wep'" in l, "back: " + l[:150])
if __name__ == "__main__":
    try: main(sys.argv[1] if len(sys.argv) > 1 else None)
    finally: R.pup("set", "rt=0"); R.pup("hold", "village")
    print("PASS" if not P.bad else "FAIL: %d of the checks" % len(P.bad)); sys.exit(1 if P.bad else 0)
