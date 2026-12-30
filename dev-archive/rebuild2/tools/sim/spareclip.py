"""spareclip.py -- RE8-273 (2026-12-30), TEST ONLY: the left-hand gun's own firing clip, started by the gun's requestMotion: does the slide move?
    python spareclip.py [Attack|LastShoot|EmptyIdle|Idle] ...      the M1911 mounted on the left hand by the probe (q_spare_core.lua) first
"""
import os, sys
HERE = os.path.dirname(os.path.abspath(__file__)); sys.path.insert(0, HERE)
import probe, secondgun as G
def lua(name, *swaps):
    t = open(os.path.join(HERE, name), encoding="utf-8").read()
    for a, b in swaps:
        assert t.count(a) == 1, a; t = t.replace(a, b)
    return probe.run(t)
def motion(item, how, clip="Attack"): return lua("q_spare_motion.lua", ('2735256250, "look", "Attack", 0', '%d, "%s", "%s", 0' % (item, how, clip))).split("MotionID:")[0]
if __name__ == "__main__":
    lua("q_spare_core.lua")
    for clip in sys.argv[1:] or ["Attack"]:
        print("== " + clip); print(motion(G.M1911, "request", clip))
        for _ in range(4): print(motion(G.M1911, "look"))
