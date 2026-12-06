"""keyproof.py -- the proof of Enhanced VR Presence step 2b (2026-12-06, RE8-107): key frames on the LEMI's magazine insert.

Needs: Village in play on the OpenXR Simulator with the LEMI in hand (puppet.py run, robot_boot_slot.sh 1) and the evp
keeper (evp.py run). It writes a track with a key at frame 20 into tracks.json (Tefa's tuned first frame kept), puts the
magazine in the puppet hand (evp.py's "take"), walks the move frame by frame and reads where the mod drew the magazine,
in the gun's own axes, against the seated place. PASS when every frame lands within TOL_MM of the place the keys say, so
frames 0..20 run straight to the key and 20..60 straight up the well. Then the track is put back as it was found.

    python keyproof.py            the run (prints one line per frame and PASS / FAIL)
    python keyproof.py --keep     the same, but leave the key-20 track in tracks.json
It never brings the game's window forward and never touches the real mouse or keyboard.
"""
import json, math, os, shutil, subprocess, sys, time

HERE = os.path.dirname(os.path.abspath(__file__))
DATA = r"C:\Steam\steamapps\common\Resident Evil Village BIOHAZARD VILLAGE\reframework\data\visceral_re8"
TRACKS = os.path.join(DATA, "tracks.json")
TOL_MM = 2.0                 # the robot hand's wobble is 2 mm; the magazine rides the hand
SETTLE_S = 0.7               # the mod reads evp.json every 50 ms and writes its state four times a second
FRAMES = [0, 5, 10, 15, 20, 25, 30, 40, 50, 60]

def evp(*args):
    return subprocess.run([sys.executable, os.path.join(HERE, "evp.py"), *args], capture_output=True, text=True).stdout

def state():
    for _ in range(40):
        try: return json.load(open(os.path.join(DATA, "evp_state.json")))
        except Exception: time.sleep(0.03)
    return {}

def qconj(q): return [-q[0], -q[1], -q[2], q[3]]
def qrot(q, v):
    x, y, z, w = q
    tx, ty, tz = 2 * (y * v[2] - z * v[1]), 2 * (z * v[0] - x * v[2]), 2 * (x * v[1] - y * v[0])
    return [v[0] + w * tx + (y * tz - z * ty), v[1] + w * ty + (z * tx - x * tz), v[2] + w * tz + (x * ty - y * tx)]

def mag_in_gun(s):
    g, m = s.get("gun_w"), s.get("mag_w")
    if not g or not m: return None
    return qrot(qconj(g[3:7]), [m[i] - g[i] for i in range(3)])

def expected(keys, step):
    if step <= keys[0]["at"]: return keys[0]["pos"]
    for a, b in zip(keys, keys[1:]):
        if step <= b["at"]:
            k = (step - a["at"]) / (b["at"] - a["at"])
            return [a["pos"][i] + (b["pos"][i] - a["pos"][i]) * k for i in range(3)]
    return keys[-1]["pos"]

if __name__ == "__main__":
    keep = "--keep" in sys.argv
    backup = TRACKS + ".keyproof-backup"
    shutil.copyfile(TRACKS, backup)
    all_ = json.load(open(TRACKS))
    move = all_["3046"]["mag-insert"]
    first = move["keys"][0]["pos"] if "keys" in move else move["start"]
    # the key at 20: on the line from the seat to the well's mouth as the app first set it (-0.001, -0.115, -0.023:
    # straight down the grip), two thirds of the way down; so 20..60 is straight up the well and 0..20 comes across to it
    well = [-0.001, -0.115, -0.023]
    key20 = [round(c * 40 / 60, 4) for c in well]
    keys = [{"at": 0, "pos": first}, {"at": 20, "pos": key20}, {"at": 60, "pos": [0, 0, 0]}]
    move["keys"] = keys; move["start"] = first; move["end"] = [0, 0, 0]
    tmp = TRACKS + ".new"; json.dump(all_, open(tmp, "w")); os.replace(tmp, TRACKS)
    print("track: keys at 0 %s, 20 %s, 60 seat" % (first, key20))
    ok = True
    try:
        evp("set", "puppet=1", "lg=1", "move=mag-insert", "step=60")
        time.sleep(1.0)
        evp("set", "cmd=take"); time.sleep(1.5)
        seat = None
        evp("set", "step=60"); time.sleep(SETTLE_S)
        s = state(); seat = mag_in_gun(s)
        print("puppet %s  mag state %s  seated magazine in the gun: %s" % (s.get("puppet"), s.get("mag"), seat))
        if seat is None: print("FAIL: no magazine place in the state file"); sys.exit(1)
        worst = 0.0
        for f in FRAMES:
            evp("set", "step=%d" % f); time.sleep(SETTLE_S)
            s = state(); m = mag_in_gun(s)
            if m is None or s.get("step") is None or abs(float(s["step"]) - f) > 0.01:
                print("frame %2d: the mod has not taken the step (state step %s)" % (f, s.get("step"))); ok = False; continue
            got = [(m[i] - seat[i]) for i in range(3)]
            exp = expected(keys, f)
            d = 1000 * math.sqrt(sum((got[i] - exp[i]) ** 2 for i in range(3)))
            worst = max(worst, d)
            print("frame %2d: magazine %6.1f %6.1f %6.1f mm   keys say %6.1f %6.1f %6.1f mm   off by %.1f mm" %
                  (f, *[1000 * c for c in got], *[1000 * c for c in exp], d))
            if d > TOL_MM: ok = False
        print("worst %.1f mm (tolerance %.1f): %s" % (worst, TOL_MM, "PASS" if ok else "FAIL"))
    finally:
        evp("set", "cmd=letgo"); time.sleep(0.8)
        evp("set", "puppet=0", "lg=0", "move=")
        if not keep: shutil.copyfile(backup, TRACKS); print("tracks.json put back as it was")
        os.remove(backup)
    sys.exit(0 if ok else 1)
