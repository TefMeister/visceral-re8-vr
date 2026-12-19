"""placer.py -- RE8-200 (2026-12-19): PUT THE LEFT HAND ON THE GUN BY NUMBERS. The app's puppet hand (evp.json "pose": the
left hand IK's target in the gun's own frame) is turned so the hand's fingers point along `fingers` and its knuckle line
(index knuckle -> middle knuckle) runs along `knuckles` (both in the gun's frame), then moved until the middle finger's
knuckle stands at `at` (mm, gun frame). Read back from the mod's own drawn hand (gunshapes.lh_gun, lhand.py).

    python placer.py place <fx,fy,fz> <kx,ky,kz> <ax,ay,az> [rounds]   e.g. place -1,-0.3,0 0,0,1 -8,79,12
    python placer.py nudge <dx,dy,dz>                                     move the pose by mm (gun frame)
    python placer.py turn <axis x|y|z> <deg>                              turn the pose about the middle knuckle
    python placer.py show
Needs what partproof.py needs. Leaves the hand placed (puppet on, no zone): `python partproof.py free` lets go.
"""
import json, math, os, sys, time
HERE = os.path.dirname(os.path.abspath(__file__)); sys.path.insert(0, HERE)
import evp, lhand
from partproof import setcmd

def qmul(a, b):
    ax, ay, az, aw = a; bx, by, bz, bw = b
    return [aw * bx + ax * bw + ay * bz - az * by, aw * by - ax * bz + ay * bw + az * bx, aw * bz + ax * by - ay * bx + az * bw, aw * bw - ax * bx - ay * by - az * bz]
def qconj(q): return [-q[0], -q[1], -q[2], q[3]]
def qrot(q, v):
    x, y, z, w = q
    tx, ty, tz = 2 * (y * v[2] - z * v[1]), 2 * (z * v[0] - x * v[2]), 2 * (x * v[1] - y * v[0])
    return [v[0] + w * tx + (y * tz - z * ty), v[1] + w * ty + (z * tx - x * tz), v[2] + w * tz + (x * ty - y * tx)]
def norm(v): n = math.sqrt(sum(c * c for c in v)); return [c / n for c in v]
def cross(a, b): return [a[1] * b[2] - a[2] * b[1], a[2] * b[0] - a[0] * b[2], a[0] * b[1] - a[1] * b[0]]
def dot(a, b): return sum(a[i] * b[i] for i in range(3))
def frame(f, k):
    e1 = norm(f); e2 = norm([k[i] - dot(k, e1) * e1[i] for i in range(3)]); return e1, e2, cross(e1, e2)
def mat_to_q(m):   # rows
    t = m[0][0] + m[1][1] + m[2][2]
    if t > 0:
        s = math.sqrt(t + 1.0) * 2; return [(m[2][1] - m[1][2]) / s, (m[0][2] - m[2][0]) / s, (m[1][0] - m[0][1]) / s, 0.25 * s]
    if m[0][0] > m[1][1] and m[0][0] > m[2][2]:
        s = math.sqrt(1.0 + m[0][0] - m[1][1] - m[2][2]) * 2; return [0.25 * s, (m[0][1] + m[1][0]) / s, (m[0][2] + m[2][0]) / s, (m[2][1] - m[1][2]) / s]
    if m[1][1] > m[2][2]:
        s = math.sqrt(1.0 + m[1][1] - m[0][0] - m[2][2]) * 2; return [(m[0][1] + m[1][0]) / s, 0.25 * s, (m[1][2] + m[2][1]) / s, (m[0][2] - m[2][0]) / s]
    s = math.sqrt(1.0 + m[2][2] - m[0][0] - m[1][1]) * 2; return [(m[0][2] + m[2][0]) / s, (m[1][2] + m[2][1]) / s, 0.25 * s, (m[1][0] - m[0][1]) / s]
def rot_between(c, d):   # the turn taking frame c onto frame d: R = D * C^T
    m = [[sum(d[k][i] * c[k][j] for k in range(3)) for j in range(3)] for i in range(3)]
    return norm(mat_to_q(m))

def target_in_gun(s):
    g, t = s["gun_w"], s["ltarget_w"]
    gq = g[3:7]
    p = qrot(qconj(gq), [t[i] - g[i] for i in range(3)])
    q = qmul(qconj(gq), t[3:7])
    return [c * 1000 for c in p], q
def hand_pts(lh):
    w = lh[0:3]
    kn = lambda f: lh[3 + f * 12: 6 + f * 12]
    return w, kn(0), kn(1)
def current_pose():
    d = evp.load()
    if d.get("pose"):
        p = d["pose"]; return [c * 1000 for c in p[0:3]], p[3:7]
    return target_in_gun(evp.fresh_state(0.5))
def set_pose(p_mm, q):
    setcmd(puppet=1, lg=0, zone="", move="", pose=[round(c / 1000, 5) for c in p_mm] + [round(c, 6) for c in norm(q)])

def place(fdir, kdir, at, rounds=4):
    p, q = current_pose(); set_pose(p, q); time.sleep(1.0)
    for r in range(rounds):
        s, g, lh, w, f = lhand.read(evp.fresh_state(0.8))
        wr, ki, km = hand_pts(lh)
        cur = frame([(ki[i] + km[i]) / 2 - wr[i] for i in range(3)], [km[i] - ki[i] for i in range(3)])
        want = frame(fdir, kdir)
        R = rot_between(cur, want)
        # turn about the middle knuckle, then carry the middle knuckle onto `at`
        p, q = current_pose()
        rel = [p[i] - km[i] for i in range(3)]
        p = [km[i] + qrot(R, rel)[i] for i in range(3)]
        q = qmul(R, q)
        p = [p[i] + at[i] - km[i] for i in range(3)]
        set_pose(p, q); time.sleep(1.0)
        s, g, lh, w, f = lhand.read(evp.fresh_state(0.8))
        km2 = hand_pts(lh)[2]
        err = math.sqrt(sum((km2[i] - at[i]) ** 2 for i in range(3)))
        print("round %d: middle knuckle %s, %.1f mm from where wanted" % (r + 1, [round(c, 1) for c in km2], err))
        if err < 1.5: break
    lhand.show()

def nudge(d):
    p, q = current_pose(); set_pose([p[i] + d[i] for i in range(3)], q); time.sleep(1.0); lhand.show()

def turn(axis, deg):
    s, g, lh, w, f = lhand.read(evp.fresh_state(0.5)); km = hand_pts(lh)[2]
    a = {"x": [1, 0, 0], "y": [0, 1, 0], "z": [0, 0, 1]}[axis]; h = math.radians(deg) / 2
    R = [a[0] * math.sin(h), a[1] * math.sin(h), a[2] * math.sin(h), math.cos(h)]
    p, q = current_pose(); rel = [p[i] - km[i] for i in range(3)]
    set_pose([km[i] + qrot(R, rel)[i] for i in range(3)], qmul(R, q)); time.sleep(1.0); lhand.show()

if __name__ == "__main__":
    a = sys.argv[1:]
    v = lambda t: [float(x) for x in t.split(",")]
    if not a or a[0] == "show": lhand.show()
    elif a[0] == "place": place(v(a[1]), v(a[2]), v(a[3]), int(a[4]) if len(a) > 4 else 4)
    elif a[0] == "nudge": nudge(v(a[1]))
    elif a[0] == "turn": turn(a[1], float(a[2]))
