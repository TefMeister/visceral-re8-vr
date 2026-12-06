"""reachcheck.py -- why the robot's right arm stretches after walking or looking around (2026-12-06, Tefa: "when i move around
in the game, like walk around and just look around with mouse, the robot right hand ... stretches out again").
Reads, from the mod's state file, how far the right hand is from the neck and where it sits in the body's own axes, while
the robot turns (right stick) and walks (left stick); the robot's controllers stay put in the room the whole time.
    python reachcheck.py
"""
import math, os, subprocess, sys, time
HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
import evp

def qinv_rot(q, v):
    x, y, z, w = q; x, y, z = -x, -y, -z
    tx, ty, tz = 2 * (y * v[2] - z * v[1]), 2 * (z * v[0] - x * v[2]), 2 * (x * v[1] - y * v[0])
    return [v[0] + w * tx + (y * tz - z * ty), v[1] + w * ty + (z * tx - x * tz), v[2] + w * tz + (x * ty - y * tx)]

def yaw(q): return math.degrees(math.atan2(2 * (q[3] * q[1] + q[0] * q[2]), 1 - 2 * (q[1] * q[1] + q[0] * q[0])))

def look(tag):
    time.sleep(0.6)
    s = evp.state()
    b, r, n, c = s.get("body_w"), s.get("rhand_w"), s.get("neck_w"), s.get("cam_w")
    if not (b and r and n and c): print(tag, "no reading"); return
    inbody = qinv_rot(b[3:7], [r[i] - b[i] for i in range(3)])
    d = math.dist(r[:3], n[:3])
    print("%-22s hand from neck %.2f m | hand in the body's axes: right %.2f up %.2f ahead %.2f | body yaw %6.1f camera yaw %6.1f (diff %5.1f)" %
          (tag, d, -inbody[0], inbody[1], -inbody[2], yaw(b[3:7]), yaw(c[3:7]), (yaw(c[3:7]) - yaw(b[3:7]) + 540) % 360 - 180))

def stick(which, x, y, secs):
    subprocess.run([sys.executable, os.path.join(HERE, "puppet.py"), "set", "%s=%g,%g" % (which, x, y)], capture_output=True)
    time.sleep(secs)
    subprocess.run([sys.executable, os.path.join(HERE, "puppet.py"), "set", "%s=0,0" % which], capture_output=True)

if __name__ == "__main__":
    look("still")
    stick("rstick", 0.8, 0, 0.8); look("after a turn right")
    time.sleep(2); look("2 s later")
    stick("rstick", -0.8, 0, 0.8); look("after a turn back")
    stick("lstick", 0, 0.8, 1.2); look("after walking ahead")
    time.sleep(2); look("2 s later")
