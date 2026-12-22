"""zonelook.py -- RE8-223 (2026-12-22): WHERE DO A GUN'S ZONES SIT? Puts each named gun in the robot's hand (the app's
"gun:<item>" command), prints every zone's middle in the gun's own frame, and photographs the gun from its right and left
with every zone shrunk to a 2.5 cm marker (so the metal shows); zones.json is put back as it was afterwards.

    python zonelook.py <picture folder> [tag] [name ...]      names as in gunsurvey.py's GUNS (default: the long guns)
Needs Village in play on the OpenXR Simulator, puppet.py run, evp.py run, spheres.txt in the data folder; the app closed.
Tefa's learned-hold files are kept and put back (F-507).
"""
import json, os, sys, time
HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
import evp, gunview, maground as M, rackround as R, zoneset
from gunsurvey import GUNS

LONG = ["F2", "WCX", "Dragoon", "SYG-12", "W870", "M1897"]
ZONES = ["slide", "slide-left", "mag", "mag-hc", "grip", "well"]

if __name__ == "__main__":
    out = sys.argv[1]; tag = sys.argv[2] if len(sys.argv) > 2 else "look"
    names = sys.argv[3:] or LONG
    kept = M.keep_learned()
    whole = open(zoneset.FILE, "rb").read()
    try:
        for name, item, num in GUNS:
            if name not in names: continue
            open(zoneset.FILE, "wb").write(whole)
            evp.head([0, 1.7, 0, 0, 0])
            d = evp.load(); M.say(cmd="gun:%d" % item, cmd_seq=int(d.get("cmd_seq", 0)) + 1, puppet=0, fly=0, lg=0, zone="", pose=None)
            R.pup("hold", "village"); time.sleep(6)
            print("==", name, num); zoneset.where()
            z = json.loads(whole.decode("utf-8"))
            for k in ZONES: z.setdefault(str(num), {}).setdefault(k, {})["r"] = 0.025
            json.dump(z, open(zoneset.FILE, "w", encoding="utf-8"), separators=(",", ":"))
            M.say(fly=1, puppet=1); time.sleep(1.5); evp.room_map()
            pics = gunview.shot(os.path.join(out, "%s-%s" % (tag, name.lower())), ["right", "left"], 60, [0, 40, 200])
            if pics: gunview.sheet(os.path.join(out, "%s-%s-sheet.png" % (tag, name.lower())), pics)
            for p in pics: os.remove(p)
    finally:
        open(zoneset.FILE, "wb").write(whole)
        M.say(fly=0, puppet=0); evp.head([0, 1.7, 0, 0, 0])
        M.put_learned_back(kept)
