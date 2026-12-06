"""pickmark.py -- Enhanced VR Presence step 2d (2026-12-06): the window's rule tested by eye. Takes a picture of Village's
window and draws where the rule says the gun, both hands and the magazine are (and the zones' middles); a person, or the
session, then looks whether each mark sits on its thing. The rule (a guess to prove): the window is the LEFT eye's picture
(the simulator's eye size and lens angles, get_projection_log), stretched to the window: the whole eye, its width and height each scaled to the window's.

    python pickmark.py out.png [eye]     eye: the eye's place from the game camera along its own x, metres (default -0.0315,
                                         the left eye for a 63 mm IPD; 0 = the camera itself)
"""
import json, math, os, sys
from PIL import ImageDraw
HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
import evp, gameshot

EYE_W, EYE_H = 1280, 1400
FOV = {"aL": -0.942478, "aR": 0.698132, "aU": 0.767596, "aD": -0.94719}   # the left eye, simulator 2026-12-06

def qrot_inv(q, v):
    x, y, z, w = q
    x, y, z = -x, -y, -z
    tx, ty, tz = 2 * (y * v[2] - z * v[1]), 2 * (z * v[0] - x * v[2]), 2 * (x * v[1] - y * v[0])
    return [v[0] + w * tx + (y * tz - z * ty), v[1] + w * ty + (z * tx - x * tz), v[2] + w * tz + (x * ty - y * tx)]

def to_window(cam, p, W, H, eye=-0.0315):
    v = qrot_inv(cam[3:7], [p[i] - cam[i] for i in range(3)])
    v = [v[0] - eye, v[1], v[2]]
    if v[2] >= -1e-4: return None
    tx, ty = v[0] / -v[2], v[1] / -v[2]
    l, r, u, d = (math.tan(FOV[k]) for k in ("aL", "aR", "aU", "aD"))
    ex = (tx - l) / (r - l) * EYE_W
    ey = (u - ty) / (u - d) * EYE_H
    return ex * W / EYE_W, ey * H / EYE_H          # the whole eye, stretched to the window (wider than tall)

if __name__ == "__main__":
    out = sys.argv[1]
    eye = float(sys.argv[2]) if len(sys.argv) > 2 else -0.0315
    s = evp.state()
    img, _ = gameshot.grab()
    W, H = img.size
    dr = ImageDraw.Draw(img)
    marks = [("gun", s.get("gun_w"), (255, 60, 60)), ("Lhand", s.get("lhand_w"), (60, 255, 60)), ("Rhand", s.get("rhand_w"), (60, 160, 255)), ("mag", s.get("mag_w"), (255, 230, 0))]
    marks += [(z["id"], z["w"], (255, 0, 255)) for z in s.get("zones", [])]
    for name, p, col in marks:
        if not p: continue
        q = to_window(s["cam_w"], p, W, H, eye)
        if q is None: continue
        x, y = q
        dr.ellipse([x - 9, y - 9, x + 9, y + 9], outline=col, width=3)
        dr.text((x + 12, y - 8), name, fill=col)
        print("%-10s %7.0f %7.0f" % (name, x, y))
    img.resize((W // 2, H // 2)).save(out)
