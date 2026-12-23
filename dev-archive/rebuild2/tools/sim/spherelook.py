"""spherelook.py -- RE8-219 / RE8-238 (2026-12-23): A PICTURE OF THE SPHERES TAB'S SPHERES IN THE GAME. For the test only:
one on the left index fingertip with a node, one on the chest, one fixed in the world 12 cm beside the left hand; pictures
from two sides; handzones.json and solids.json are put back byte for byte.
    python spherelook.py <picture folder>
Needs Village in play on the OpenXR Simulator (puppet.py run, evp.py run); the app closed.
"""
import json, os, sys, time
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import evp, gameshot, gunview, rackround as R
out = sys.argv[1]; os.makedirs(out, exist_ok=True)
H, S = os.path.join(evp.DATA, "handzones.json"), os.path.join(evp.DATA, "solids.json")
old = {p: open(p, "rb").read() for p in (H, S)}
try:
    R.pup("set", "wobble=0"); R.glide([-0.25, 1.40, -0.40], 0.6); time.sleep(0.8)
    s = evp.fresh_state(); l = s["lhand_w"][:3]
    json.dump({"show": True, "sel": 0, "node": -1, "zones": [{"arm": "L", "shape": 2, "x": 0.0, "y": 0.0, "z": 0.0, "len": 0.03, "r": 0.016, "rgb": [1, 0.6, 0.1],
              "yaw": 0, "pitch": 0, "nodes": [{"x": 0.0, "y": 0.05, "z": 0.0, "r": 0.006}]}]}, open(H, "w"))
    json.dump({"sel": -1, "node": -1, "show": True, "spheres": [
        {"name": "test world", "on": "world", "wx": l[0], "wy": l[1] + 0.02, "wz": l[2] - 0.14, "x": 0, "y": 0, "z": 0, "len": 0.0, "r": 0.05, "rgb": [1, 0.1, 0.1]},
        {"name": "test chest", "on": "chest", "x": 0, "y": 0, "z": 0.12, "len": 0.0, "r": 0.07, "rgb": [0.1, 1, 0.2]}]}, open(S, "w"))
    time.sleep(3.0); s = evp.fresh_state(); print("handzones", s["handzones"]); print("solids", s["solids"])
    gameshot.grab()[0].save(os.path.join(out, "own-eyes.png"))
    d = evp.load(); d["fly"] = 1; evp.save(d); time.sleep(2.0); m = evp.room_map()
    for n, off in (("side-a", [0.0, 0.18, 0.45]), ("side-b", [0.0, 0.30, -0.45])):
        gunview.look(l, [l[i] + off[i] for i in range(3)], m); time.sleep(0.9); gameshot.grab()[0].save(os.path.join(out, n + ".png"))
finally:
    for p, b in old.items(): open(p, "wb").write(b)
    evp.head([0.0, 1.7, 0.0, 0.0, 0.0]); time.sleep(0.6)
    d = evp.load(); d["fly"] = 0; evp.save(d); R.pup("set", "wobble=0.002"); R.pup("hold", "village")
    print("files back:", all(open(p, "rb").read() == b for p, b in old.items()))
