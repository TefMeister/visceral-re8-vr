"""gunview.py -- RE8-198 (2026-12-19): THE GUN FROM EVERY SIDE. Flies the OpenXR Simulator's head round a point of the gun in
hand (given in the GUN's own frame: +x its left, +y up, +z towards the muzzle, millimetres) and takes the game window's
picture from each side, so a collision shape can be fitted to the metal, and a hand checked frame by frame.

    python gunview.py shot <out-prefix> [views] [cm] [x,y,z]
            views: any of left,right,top,bottom,front,back,ul,ur (comma list; default the six sides); cm: the camera's
            distance (default 22); x,y,z: the point looked at, mm in the gun's frame (default 0,40,50: the LEMI's middle)
    python gunview.py sheet <out.png> <picture> ...     the pictures side by side (2 rows), each with its name on it
Needs: the game in play with a gun, the robot hands (puppet.py run) and the keeper (`python evp.py run`) going, the body
held (`python evp.py set fly=1 puppet=1`), the room mapped (`python evp.py map`). Never touches the real mouse or keyboard.
"""
import math, os, sys, time
HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
import evp

# the camera's way from the point, in the gun's frame (a little off the axis, so the view never looks straight up / down)
VIEWS = {"left": (1, 0.05, 0), "right": (-1, 0.05, 0), "top": (0, 1, -0.12), "bottom": (0, -1, -0.12),
         "front": (0, 0.05, 1), "back": (0, 0.05, -1), "ul": (0.7, 0.55, -0.2), "ur": (-0.7, 0.55, -0.2)}

def qrot(q, v):
    x, y, z, w = q
    tx, ty, tz = 2 * (y * v[2] - z * v[1]), 2 * (z * v[0] - x * v[2]), 2 * (x * v[1] - y * v[0])
    return [v[0] + w * tx + (y * tz - z * ty), v[1] + w * ty + (z * tx - x * tz), v[2] + w * tz + (x * ty - y * tx)]

def gun_point(g, local_mm):
    l = [c / 1000.0 for c in local_mm]
    r = qrot(g[3:7], l)
    return [g[i] + r[i] for i in range(3)]

def look(target_w, from_w, m):
    t, h = evp.to_room(m, target_w), evp.to_room(m, from_w)
    dx, dy, dz = t[0] - h[0], t[1] - h[1], t[2] - h[2]
    yaw, pitch = math.degrees(math.atan2(-dx, -dz)), math.degrees(math.atan2(dy, math.hypot(dx, dz)))
    cur = evp.load(evp.MAP, {}).get("head", evp.HOME_HEAD)
    n = max(2, int(evp.dist(cur, h) / 0.15) + 1)
    for i in range(1, n + 1):
        evp.head([cur[j] + (h[j] - cur[j]) * i / n for j in range(3)] + [yaw, pitch]); time.sleep(0.1)

def shot(prefix, views, cm, local_mm):
    import gameshot
    m = evp.load(evp.MAP, {})
    if "yaw" not in m: m = evp.room_map()
    out = []
    for v in views:
        s = evp.fresh_state(0.3)
        g = s.get("gun_w")
        if not g: print("no gun in the state file"); return out
        p = gun_point(g, local_mm)
        d = VIEWS[v]
        n = math.sqrt(sum(c * c for c in d))
        off = qrot(g[3:7], [c / n * cm / 100.0 for c in d])
        look(p, [p[i] + off[i] for i in range(3)], m)
        time.sleep(0.9)
        img, _ = gameshot.grab()
        path = "%s-%s.png" % (prefix, v)
        img.save(path)
        out.append(path)
    return out

def sheet(out, pics):
    from PIL import Image, ImageDraw
    ims = [Image.open(p) for p in pics]
    w, h = ims[0].size
    k = 0.5
    cols = (len(ims) + 1) // 2 if len(ims) > 3 else len(ims)
    rows = (len(ims) + cols - 1) // cols
    W, H = int(w * k), int(h * k)
    s = Image.new("RGB", (W * cols, H * rows), (0, 0, 0))
    for i, (im, p) in enumerate(zip(ims, pics)):
        t = im.resize((W, H))
        ImageDraw.Draw(t).text((8, 8), os.path.splitext(os.path.basename(p))[0], fill=(255, 255, 0))
        s.paste(t, ((i % cols) * W, (i // cols) * H))
    s.save(out)
    print(out, s.size)

if __name__ == "__main__":
    act = sys.argv[1] if len(sys.argv) > 1 else ""
    if act == "shot":
        views = sys.argv[3].split(",") if len(sys.argv) > 3 else ["left", "right", "top", "bottom", "front", "back"]
        cm = float(sys.argv[4]) if len(sys.argv) > 4 else 22.0
        local = [float(x) for x in sys.argv[5].split(",")] if len(sys.argv) > 5 else [0.0, 40.0, 50.0]
        for p in shot(sys.argv[2], views, cm, local): print(p)
    elif act == "sheet":
        sheet(sys.argv[2], sys.argv[3:])
    else:
        print(__doc__)
