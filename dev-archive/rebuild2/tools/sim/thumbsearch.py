# 2026-12-20 (RE8-200): kept from the LEMI thumb fix; see modding-notes/HAND-HOLD-PLAYBOOK.md
import json, math, os, sys, time, itertools
sys.path.insert(0, os.path.expanduser("~/github-backups/visceral-re8-vr/dev-archive/rebuild2/tools/sim"))
import evp
P = r"C:/Steam/steamapps/common/Resident Evil Village BIOHAZARD VILLAGE/reframework/data/hand_poser/guns/" + os.environ.get("POSEFILE", "LEMI @ slide from the left.json")
Z0, Z1 = float(os.environ.get("ZMIN", "-22")), float(os.environ.get("ZMAX", "60"))
def setj(j):
    d = json.load(open(P)); d["joints"].update(j); json.dump(d, open(P, "w"), separators=(",", ":"))
def side_dist(p):   # to the slide's left face, x = 19 (skin), y 40..62, z -22..60
    y = min(max(p[1], 40), 62); z = min(max(p[2], Z0), Z1); return math.dist(p, (19, y, z))
res = []
for y1, z1, y2, z2 in itertools.product((-30, -15, 0, 15, 30, 45), (0, 15, 30), (-30, 0, 30), (-40, -15, 10)):
    setj({"L_Thumb1": [0, y1, z1], "L_Thumb2": [0, y2, z2], "L_Thumb3": [0, 0, 0]}); time.sleep(0.35)
    s = evp.fresh_state(0.8); lh = s["gunshapes"]["lh_gun"]; t = [lh[51 + k * 3: 54 + k * 3] for k in range(4)]
    allgap = s["fingers"]["l_mm"][4]; gungap = s["gunshapes"]["l_mm"][4]
    pad = [(t[2][i] + t[3][i]) / 2 for i in range(3)]
    score = side_dist(pad) + side_dist(t[3]) * 0.5 + (0 if min(allgap, gungap) > -1 else 100 + 5 * -min(allgap, gungap))
    res.append((round(score, 1), (y1, z1, y2, z2), [round(c) for c in t[1]], [round(c) for c in t[3]], round(allgap, 1), round(gungap, 1)))
res.sort(); [print(r) for r in res[:10]]
