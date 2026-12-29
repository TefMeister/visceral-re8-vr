"""tiltlook.py -- F-742 / RE8-355 (2026-12-29): DOES TILT TURN A HAND SPHERE? A long shape 16 cm past the left index fingertip (clear of the hand wall's own drawn balls) at TILT 0, 45 and 80, then TURN 45: four
pictures side by side, seen from the hand's side. handzones.json is put back byte for byte.
    python tiltlook.py <picture file>
Needs Village in play on the OpenXR Simulator (puppet.py run, evp.py run); the app closed. About 25 s."""
import json, os, sys, time
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import evp, gameshot, gunview, rackround as R
from PIL import Image, ImageChops
H = os.path.join(evp.DATA, "handzones.json"); old = open(H, "rb").read(); pics = []
def put(yaw, pitch):
    json.dump({"show": True, "sel": 0, "node": -1, "zones": [{"arm": "L", "shape": 2, "x": 0.16, "y": 0, "z": 0, "len": 0.16, "r": 0.012, "rgb": [1, 0.6, 0.1], "yaw": yaw, "pitch": pitch, "nodes": []}]}, open(H, "w"))
try:
    R.pup("set", "wobble=0"); R.glide([-0.10, 1.45, -0.45], 0.6); time.sleep(0.6); l = evp.fresh_state()["lhand_w"][:3]
    d = evp.load(); d["fly"] = 1; evp.save(d); time.sleep(1.5); m = evp.room_map(); gunview.look(l, [l[0] + 0.05, l[1] + 0.25, l[2] + 0.35], m); time.sleep(0.8)
    for yaw, pitch in ((0, 0), (0, 45), (0, 80), (45, 0)):
        put(yaw, pitch); time.sleep(2.6); im = gameshot.grab()[0].convert("RGB"); w, h = im.size; pics.append(im.crop((w // 4, h // 4, 3 * w // 4, 3 * h // 4)))
finally:
    open(H, "wb").write(old); evp.head([0.0, 1.7, 0.0, 0.0, 0.0]); time.sleep(0.6); d = evp.load(); d["fly"] = 0; evp.save(d); R.pup("set", "wobble=0.002"); R.pup("hold", "village")
    print("file back:", open(H, "rb").read() == old)
w, h = pics[0].size; o = Image.new("RGB", (w * len(pics), h)); [o.paste(p, (i * w, 0)) for i, p in enumerate(pics)]; o.resize((o.width // 2, h // 2)).save(sys.argv[1])
moved = [sum(1 for v in ImageChops.difference(pics[0], p).convert("L").tobytes() if v > 25) for p in pics[1:]]
print("TILTLOOK %s (pixels changed against TILT 0: tilt 45 %d, tilt 80 %d, turn 45 %d)" % ("PASS" if min(moved) > 300 else "FAIL", *moved))
