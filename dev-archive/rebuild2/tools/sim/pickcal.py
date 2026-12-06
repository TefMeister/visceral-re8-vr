"""pickcal.py -- Enhanced VR Presence step 2d (2026-12-06, RE8-107; plan 2026-12-06b, D4): how a point of the game world
lands in Village's own window, measured. The app turns a left click on the window into a line from the camera and picks
the thing that line passes through, so it needs the window's rule; nobody had measured it.

Needs Village in play on the OpenXR Simulator with the LEMI (puppet.py run, robot_boot_slot.sh 1) and evp.py run.
For each camera spot (the simulator's head moved around where it stands, the fly switch on so the body stays): the
magazine zone's sphere is lit and put out (zones_open.json), a picture of the window is taken each way, and the sphere is
where the two differ. Beside it: the game camera (evp_state.json cam_w) and the zone's middle in the world.

    python pickcal.py collect out.json      the spots (about a minute)
    python pickcal.py fit out.json          fits the rule, prints each spot's miss in pixels and the numbers for the app
It never brings the game's window forward and never touches the real mouse or keyboard.
"""
import json, math, os, sys, time
import numpy as np

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
import evp, gameshot

DATA = evp.DATA
OPEN = os.path.join(DATA, "zones_open.json")
SIM = os.path.join(os.environ["LOCALAPPDATA"], "OpenXR-Simulator", "runtime_status.json")
ZONE = "mag"
SETTLE_S = 1.2
# around where the head stands: (right m, up m, back m, yaw deg left, pitch deg up)
SPOTS = [(0, 0, 0, 0, 0), (0.05, 0, 0, 0, 0), (-0.05, 0, 0, 0, 0), (0, 0.04, 0, 0, 0), (0, -0.04, 0, 0, 0), (0, 0, 0.08, 0, 0),
         (0, 0, 0, 6, 0), (0, 0, 0, -6, 0), (0, 0, 0, 0, 5), (0, 0, 0, 0, -5), (0.04, 0.03, 0.05, -4, 3), (-0.04, -0.02, 0.06, 5, -3)]

def open_row(key):
    t = int(time.time())
    tmp = OPEN + ".new"
    open(tmp, "w").write('{ "key": "%s", "t": %d }' % (key, t))
    os.replace(tmp, OPEN)

def head_now():
    h = json.load(open(SIM))["head_tracking"]
    p = h["position"]
    return [p["x"], p["y"], p["z"], math.degrees(h.get("yaw", 0)), math.degrees(h.get("pitch", 0))]

def zone_w(s):
    for z in s.get("zones", []):
        if z["id"] == ZONE: return z["w"]
    return None

def blob(a, b, noise=None):
    # the sphere = where the two pictures differ a lot; small changes (the robot hand's 2 mm wobble, lighting) are left out by
    # keeping only the largest connected patch (a coarse grid of 8 px cells, flood-filled)
    d = np.abs(np.asarray(a, dtype=np.int32) - np.asarray(b, dtype=np.int32)).sum(axis=2)
    m = d > 90
    if m.sum() < 30: return None
    H, W = m.shape
    c = m[:H // 8 * 8, :W // 8 * 8].reshape(H // 8, 8, W // 8, 8).mean(axis=(1, 3)) > 0.35
    seen = np.zeros_like(c); best = []
    for y0, x0 in zip(*np.nonzero(c)):
        if seen[y0, x0]: continue
        stack, part = [(y0, x0)], []
        seen[y0, x0] = True
        while stack:
            y, x = stack.pop(); part.append((y, x))
            for yy, xx in ((y + 1, x), (y - 1, x), (y, x + 1), (y, x - 1)):
                if 0 <= yy < c.shape[0] and 0 <= xx < c.shape[1] and c[yy, xx] and not seen[yy, xx]:
                    seen[yy, xx] = True; stack.append((yy, xx))
        if len(part) > len(best): best = part
    if len(best) < 4: return None
    ys = np.array([p[0] for p in best]) * 8 + 4; xs = np.array([p[1] for p in best]) * 8 + 4
    edge = xs.min() < 12 or ys.min() < 12 or xs.max() > W - 12 or ys.max() > H - 12
    return [float(xs.mean()), float(ys.mean()), len(best) * 64, [int(xs.min()), int(ys.min()), int(xs.max()), int(ys.max())], bool(edge)]

def collect(out):
    evp.save(dict(evp.load(), fly=1, puppet=1, lg=1, zone=ZONE, move="")); evp.save(evp.said(evp.load()), evp.SAID)
    time.sleep(1.0)
    base = head_now()
    # aim at the sphere first, so it sits whole near the middle: its place in the camera's axes gives the turn
    s0 = evp.state(); w = zone_w(s0)
    if w and s0.get("cam_w"):
        v = qrot_inv(s0["cam_w"][3:7], [w[i] - s0["cam_w"][i] for i in range(3)])
        base[3] -= math.degrees(math.atan2(v[0], -v[2]))
        base[4] += math.degrees(math.atan2(v[1], math.hypot(v[0], v[2])))
        base[3] = max(-60, min(60, base[3])); base[4] = max(-70, min(70, base[4]))
    print("head at", ["%.3f" % v for v in base])
    rows = []
    try:
        for sp in SPOTS:
            yaw = math.radians(base[3])
            # right of the head in the room: (cos yaw, 0, -sin yaw); back: (sin yaw, 0, cos yaw)
            x = base[0] + sp[0] * math.cos(yaw) + sp[2] * math.sin(yaw)
            z = base[2] - sp[0] * math.sin(yaw) + sp[2] * math.cos(yaw)
            evp.head([x, base[1] + sp[1], z, base[3] + sp[3], base[4] + sp[4]])
            time.sleep(SETTLE_S)
            open_row(ZONE); time.sleep(0.8)
            on, rect = gameshot.grab(); s1 = evp.state()
            open_row(""); time.sleep(0.8)
            off, _ = gameshot.grab(); s2 = evp.state()
            b = blob(on, off)
            row = {"spot": sp, "px": b, "size": on.size, "cam_w": s1.get("cam_w"), "cam_w2": s2.get("cam_w"), "zone_w": zone_w(s1), "zone_r": next((z["r"] for z in s1.get("zones", []) if z["id"] == ZONE), None)}
            rows.append(row)
            print(sp, "sphere at", None if b is None else ("%.0f %.0f (%d px)" % (b[0], b[1], b[2])))
    finally:
        evp.head(base); time.sleep(1.0)
        open_row("")
    json.dump(rows, open(out, "w"), indent=1)
    print("saved", out)

def qrot_inv(q, v):
    x, y, z, w = q
    x, y, z = -x, -y, -z
    tx, ty, tz = 2 * (y * v[2] - z * v[1]), 2 * (z * v[0] - x * v[2]), 2 * (x * v[1] - y * v[0])
    return [v[0] + w * tx + (y * tz - z * ty), v[1] + w * ty + (z * tx - x * tz), v[2] + w * tz + (x * ty - y * tx)]

def cam_space(row, eye):
    c, p = row["cam_w"], row["zone_w"]
    v = qrot_inv(c[3:7], [p[i] - c[i] for i in range(3)])
    return [v[0] - eye[0], v[1] - eye[1], v[2] - eye[2]]

def fit(path):
    rows = [r for r in json.load(open(path)) if r["px"] and r["cam_w"] and r["zone_w"] and not (len(r["px"]) > 4 and r["px"][4])]
    W, H = rows[0]["size"]
    print(len(rows), "spots with a sphere; window", W, H)
    # the rule: the camera looks down -Z, x right, y up. px = cx + fx * x / -z ; py = cy - fy * y / -z ; with the eye
    # standing ex, ey, ez from the game camera (in the camera's axes). Fitted by Gauss-Newton from a plain start.
    def pred(prm, r):
        fx, fy, cx, cy, ex, ey, ez = prm
        v = cam_space(r, (ex, ey, ez))
        return cx + fx * v[0] / -v[2], cy - fy * v[1] / -v[2]
    prm = np.array([W * 0.5, W * 0.5, W / 2, H / 2, 0.0, 0.0, 0.0])
    for it in range(60):
        res, J = [], []
        for r in rows:
            u, v = pred(prm, r)
            res += [u - r["px"][0], v - r["px"][1]]
            row_u, row_v = [], []
            for k in range(len(prm)):
                d = np.zeros(len(prm)); d[k] = 1e-4 * (1 if k >= 4 else 10)
                u2, v2 = pred(prm + d, r)
                row_u.append((u2 - u) / d[k]); row_v.append((v2 - v) / d[k])
            J += [row_u, row_v]
        res, J = np.array(res), np.array(J)
        step, *_ = np.linalg.lstsq(J, -res, rcond=None)
        prm = prm + step
        if np.abs(step).max() < 1e-6: break
    worst = 0
    for r in rows:
        u, v = pred(prm, r)
        e = math.hypot(u - r["px"][0], v - r["px"][1]); worst = max(worst, e)
        print("spot", r["spot"], "seen %.0f %.0f  rule %.0f %.0f  miss %.1f px" % (r["px"][0], r["px"][1], u, v, e))
    fx, fy, cx, cy, ex, ey, ez = prm
    print("fx %.1f fy %.1f cx %.1f cy %.1f  eye %.4f %.4f %.4f m   worst miss %.1f px" % (fx, fy, cx, cy, ex, ey, ez, worst))
    print("as fractions of the window: fx/W %.5f fy/H %.5f cx/W %.5f cy/H %.5f" % (fx / W, fy / H, cx / W, cy / H))
    return prm, worst

if __name__ == "__main__":
    if sys.argv[1] == "collect": collect(sys.argv[2])
    else: fit(sys.argv[2])
