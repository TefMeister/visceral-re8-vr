"""shotlook.py -- RE8-273 (2026-12-30): WHAT A SHOT IS, right hand against left. TEST ONLY, about a minute; the probe's own calls, not the mod's.
    python shotlook.py [picture folder]
The M1911 gets rounds in the right hand; the LEMI fires once from there (what the game calls, in order); then the M1911 is mounted on the left
hand by the probe and fires by shoot() alone, then by shootStart / shoot / shootEnd: the same count, its rounds, its own motion right after.
Needs Village in play on the OpenXR Simulator (puppet.py run, probe.py in) and evp.py run; the app closed.
"""
import os, sys, threading, time
HERE = os.path.dirname(os.path.abspath(__file__)); sys.path.insert(0, HERE)
import playround as P, probe, rackround as R, secondgun as G

def lua(name, *swaps):
    t = open(os.path.join(HERE, name), encoding="utf-8").read()
    for a, b in swaps:
        assert t.count(a) == 1, (name, a); t = t.replace(a, b)
    return probe.run(t)
def fire(how, item=G.M1911): return lua("q_spare_fire.lua", ('2735256250, "look"', '%d, "%s"' % (item, how)))
def say(title, text): print("== " + title + "\n   " + str(text).strip().replace("\n", "\n   "), flush=True)
def burst(folder, name):
    if folder:
        for i in range(4): G.picture(folder, "%s_%d" % (name, i))

folder = sys.argv[1] if len(sys.argv) > 1 else None
P.gun(G.M1911, 5.0); print("M1911:", R.load(5)); P.gun(G.LEMI, 4.0); print("LEMI:", R.load(5))
say("the counters", lua("q_shot_watch.lua")[:300]); lua("q_shot_watch.lua")
say("LEMI before", fire("look", G.LEMI)); R.pup("tap", "rt", "0.15"); say("LEMI right after RT", fire("look", G.LEMI)); time.sleep(1.0); say("what the game called for it", lua("q_shot_watch.lua"))
say("the M1911 mounted on the left hand", lua("q_spare_core.lua")); G.mirrored_hold(); say("where", G.ask("q_two_guns.lua")); G.picture(folder, "mounted")
for how in ("shoot", "start"):
    say("M1911, " + how, fire(how)); burst(folder, how); say("right after", fire("look")); time.sleep(0.8); say("what that called", lua("q_shot_watch.lua"))
say("taken off", lua("q_spare_core.lua", ('1, "other"', '1, "off"'))); R.pup("hold", "village")
