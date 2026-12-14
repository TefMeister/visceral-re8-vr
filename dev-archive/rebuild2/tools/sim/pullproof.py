"""pullproof.py -- RE8-140 (2026-12-14): THE PULL IN PLAY, by the robot's left hand. The hand glides into the row's zone,
LG docks it, LT makes the pull live, the hand glides back along the gun's own travel line in steps; each step prints how
far the mod says the part is pulled and where the drawn hand is in the gun's axes. Then LT off (the part runs home), LG off,
the hand back by the side.

    python pullproof.py [row] [cm] [steps]     row = part | slide-left | grip (default part), cm pulled (default 5), steps (default 5)
Needs puppet.py run, the game in play, the app's hand FREE (no HAND ON). Never touches the real mouse or keyboard.
"""
import os, subprocess, sys, time
HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
import evp, partproof as P

def pup(*a): subprocess.run([sys.executable, os.path.join(HERE, "puppet.py")] + list(a), capture_output=True)

def qrot(q, v):
    x, y, z, w = q
    tx, ty, tz = 2 * (y * v[2] - z * v[1]), 2 * (z * v[0] - x * v[2]), 2 * (x * v[1] - y * v[0])
    return [v[0] + w * tx + (y * tz - z * ty), v[1] + w * ty + (z * tx - x * tz), v[2] + w * tz + (x * ty - y * tx)]

def line(tag):
    s = evp.fresh_state(0.7)
    part = s.get("part") or {}
    fmt = lambda v: "none" if v is None else " ".join("%7.1f" % (x * 1000) for x in v)
    print("%-14s pulled %s by %-4s | joint (mm) %s | hand in gun (mm) %s | dock %s spot '%s' pose '%s'" % (
        tag, "%.3f" % part.get("p", -1), part.get("by"), fmt(s.get("part_at")), fmt(P.in_gun(s, "lhand_w")), s.get("dock"), s.get("lspot"), s.get("lpose")))
    return s

if __name__ == "__main__":
    row = sys.argv[1] if len(sys.argv) > 1 else "part"
    cm = float(sys.argv[2]) if len(sys.argv) > 2 else 5.0
    steps = int(sys.argv[3]) if len(sys.argv) > 3 else 5
    m = evp.load(evp.MAP, {})
    if "yaw" not in m: m = evp.room_map()
    s = evp.fresh_state()
    zone = next((z for z in s.get("zones", []) if z["id"] == row), None)
    if zone is None: sys.exit("the gun in hand has no zone '%s'" % row)
    g = s["gun_w"]
    at = evp.to_room(m, zone["w"])
    back_w = [zone["w"][i] + qrot(g[3:7], [0, 0, -cm / 100.0])[i] for i in range(3)]
    back = evp.to_room(m, back_w)
    pup("glide", "left", "%.4f,%.4f,%.4f" % tuple(at), "0.8"); time.sleep(1.2)
    line("in the zone")
    pup("set", "lg=1"); time.sleep(0.5)
    line("LG held")
    pup("set", "lt=1"); time.sleep(0.4)
    line("LT held")
    for i in range(1, steps + 1):
        k = i / steps
        pup("glide", "left", "%.4f,%.4f,%.4f" % tuple(at[j] + (back[j] - at[j]) * k for j in range(3)), "0.3"); time.sleep(0.6)
        line("back %.1f cm" % (cm * k))
    pup("set", "lt=0"); time.sleep(0.5)
    line("LT let go")
    pup("set", "lg=0"); time.sleep(0.4)
    line("LG let go")
    pup("hold", "village")
