"""handtuneproof.py -- RE8-150..154 (2026-12-16), the mod's side of the hand tuning, proven with the robot's left hand:

    free      the new spot names: the hand by the side = "free"
    near      RE8-153: the hand shifted by how deep it is in the slide's zone (a test move "near-part" in tracks.json)
    hold      RE8-154 B: the docked hand moved by a hold key ("hold-mag": the magazine zone has no move of its own)
    mag       RE8-151: the magazine in the hand moved by magtune.json; the seated magazine untouched
    show      RE8-150: the app shows a spot: the hand takes that spot's pose where it is (evp.json "show_spot")

    python handtuneproof.py [free near hold mag show]      (none named = all, in that order)
Needs puppet.py run, the game in play with the LEMI, the app's hand FREE. Every file it changes is put back as it was.
Never touches the real mouse or keyboard.
"""
import json, os, shutil, subprocess, sys, time
HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
import evp, partproof as P

TRACKS = os.path.join(evp.DATA, "tracks.json")
MAGTUNE = os.path.join(evp.DATA, "magtune.json")
SAID = os.path.join(evp.DATA, "evp.json")

def pup(*a): subprocess.run([sys.executable, os.path.join(HERE, "puppet.py")] + list(a), capture_output=True)
def qrot(q, v):
    x, y, z, w = q
    tx, ty, tz = 2 * (y * v[2] - z * v[1]), 2 * (z * v[0] - x * v[2]), 2 * (x * v[1] - y * v[0])
    return [v[0] + w * tx + (y * tz - z * ty), v[1] + w * ty + (z * tx - x * tz), v[2] + w * tz + (x * ty - y * tx)]
def mm(v): return "none" if v is None else " ".join("%7.1f" % (x * 1000) for x in v)
def sub(a, b): return None if a is None or b is None else [a[i] - b[i] for i in range(3)]
def write(path, obj):
    tmp = path + ".proof"
    json.dump(obj, open(tmp, "w"))
    for _ in range(50):
        try: os.replace(tmp, path); return
        except PermissionError: time.sleep(0.01)
def room_of(m, s, row, off=(0, 0, 0)):
    zone = next((z for z in s.get("zones", []) if z["id"] == row), None)
    if zone is None: sys.exit("the gun in hand has no zone '%s'" % row)
    w = [zone["w"][i] + qrot(s["gun_w"][3:7], list(off))[i] for i in range(3)]
    return evp.to_room(m, w), zone
def glide(at, secs=0.6): pup("glide", "left", "%.4f,%.4f,%.4f" % tuple(at), str(secs)); time.sleep(secs + 0.5)

def t_free(m):
    pup("hold", "village"); time.sleep(1.0)
    s = evp.fresh_state(0.8)
    print("FREE   the hand by the side (the robot's hold has it at the left hip): spot '%s'   -> %s" % (s.get("lspot"), "PASS" if s.get("lspot") == "ready at pouch" else "look"))
    glide([-0.40, 1.45, -0.35], 0.8)                 # out to the left, away from the gun and the hip
    s = evp.fresh_state(0.8)
    print("FREE   the hand out to the left: spot '%s' pose '%s'   -> %s" % (s.get("lspot"), s.get("lpose"), "PASS" if s.get("lspot") == "free" else "FAIL"))
    pup("hold", "village"); time.sleep(1.0)

def t_near(m):
    key = {"pos": [0.0, 0.02, 0.0], "rot": [0, 0, 20]}
    s = evp.fresh_state()
    r = next(z for z in s["zones"] if z["id"] == "part")["r"]
    spots = [0.9, 0.5, 0.0]                      # how far out from the middle, in zone sizes, toward the gun's +x
    def run(tag):
        out = []
        for k in spots:
            at, _ = room_of(m, evp.fresh_state(0.3), "part", (r * k, 0, 0))
            glide(at)
            st = evp.fresh_state(0.7)
            near = st.get("near") or {}
            out.append((P.in_gun(st, "lhand_w"), near))
            print("NEAR   %-9s %.1f sizes out: hand in gun (mm) %s | depth %s frame %s wrote %s shift %s | spot '%s' pose '%s'" % (
                tag, k, mm(out[-1][0]), near.get("depth"), near.get("frame"), near.get("wrote"), near.get("shift"), st.get("lspot"), st.get("lpose")))
        return out
    base = run("no move")
    keep = TRACKS + ".before-proof"
    shutil.copy2(TRACKS, keep)
    try:
        t = json.load(open(TRACKS))
        t.setdefault("3046", {})["near-part"] = {"steps": 60, "keys": [{"at": 0, "pos": [0, 0, 0]}, dict(at=60, **key)]}
        write(TRACKS, t); time.sleep(1.2)
        got = run("with move")
        ok = True
        for i, k in enumerate(spots):
            depth = got[i][1].get("depth") or 0.0
            want = [key["pos"][j] * depth for j in range(3)]
            d = sub(got[i][0], base[i][0])
            err = None if d is None else max(abs(d[j] - want[j]) for j in range(3))
            good = err is not None and err < 0.004 and (got[i][1].get("wrote") or depth < 0.02)
            ok = ok and good
            print("NEAR   %.1f out: the drawn hand moved (mm) %s, the key at depth %.2f says %s  -> %s" % (k, mm(d), depth, mm(want), "ok" if good else "OFF"))
        print("NEAR   -> %s" % ("PASS" if ok else "FAIL"))
    finally:
        shutil.copy2(keep, TRACKS); os.remove(keep)
        pup("hold", "village"); time.sleep(1.0)

def t_hold(m):
    key = [0.012, 0.0, -0.006]
    at, _ = room_of(m, evp.fresh_state(), "mag")
    glide(at, 0.8)
    pup("set", "lg=1"); time.sleep(0.8)
    s0 = evp.fresh_state(0.7)
    print("HOLD   docked: dock %s spot '%s' hand in gun (mm) %s" % (s0.get("dock"), s0.get("lspot"), mm(P.in_gun(s0, "lhand_w"))))
    keep = TRACKS + ".before-proof"
    shutil.copy2(TRACKS, keep)
    try:
        t = json.load(open(TRACKS))
        t.setdefault("3046", {})["hold-mag"] = {"steps": 60, "keys": [{"at": 0, "pos": key}, {"at": 60, "pos": key}]}
        write(TRACKS, t); time.sleep(1.3)
        s1 = evp.fresh_state(0.7)
        d = sub(P.in_gun(s1, "lhand_w"), P.in_gun(s0, "lhand_w"))
        err = None if d is None else max(abs(d[j] - key[j]) for j in range(3))
        print("HOLD   with the key %s mm: the docked hand moved (mm) %s  -> %s" % (mm(key), mm(d), "PASS" if err is not None and err < 0.002 and s0.get("dock") else "FAIL"))
    finally:
        shutil.copy2(keep, TRACKS); os.remove(keep)
        time.sleep(1.2)
        s2 = evp.fresh_state(0.5)
        print("HOLD   the key out again: back by (mm) %s" % mm(sub(P.in_gun(s2, "lhand_w"), P.in_gun(s0, "lhand_w"))))

def t_mag(m):
    """continues from t_hold's dock (LG held on the magazine)"""
    s = evp.fresh_state()
    if not s.get("dock"):
        at, _ = room_of(m, s, "mag"); glide(at, 0.8); pup("set", "lg=1"); time.sleep(0.8)
    seat0 = P.in_gun(evp.fresh_state(), "mag_w")
    had = os.path.exists(MAGTUNE)
    if had: shutil.copy2(MAGTUNE, MAGTUNE + ".before-proof")
    try:
        write(MAGTUNE, {"3046": {"hold": {"pos": [0, 0, 0.03]}, "spare": {"pos": [0.01, 0, 0]}}}); time.sleep(1.2)
        s = evp.fresh_state()
        seat1 = P.in_gun(s, "mag_w")
        print("MAG    seated, the file in: the magazine moved (mm) %s (must be 0) | %s" % (mm(sub(seat1, seat0)), s.get("magtune")))
        pup("tap", "b", "0.12"); time.sleep(0.8)
        s = evp.fresh_state()
        print("MAG    B: magazine state %s, moved from its seat (mm) %s (fade %s)" % (s.get("mag"), mm(sub(P.in_gun(s, "mag_w"), seat0)), (s.get("magtune") or {}).get("fade")))
        at, _ = room_of(m, s, "mag", (0, -0.14, 0))
        glide(at, 1.0)
        s_on = evp.fresh_state(0.8)
        rel_on = sub(P.in_gun(s_on, "mag_w"), P.in_gun(s_on, "lhand_w"))
        print("MAG    pulled 14 cm down: state %s, magazine from the hand (mm) %s (fade %s)" % (s_on.get("mag"), mm(rel_on), (s_on.get("magtune") or {}).get("fade")))
        os.remove(MAGTUNE); time.sleep(1.3)
        s_off = evp.fresh_state(0.8)
        rel_off = sub(P.in_gun(s_off, "mag_w"), P.in_gun(s_off, "lhand_w"))
        d = sub(rel_on, rel_off)
        size = None if d is None else sum(x * x for x in d) ** 0.5
        ok = size is not None and abs(size - 0.03) < 0.003 and seat1 is not None and max(abs(x) for x in sub(seat1, seat0)) < 0.001
        print("MAG    the file out: magazine from the hand (mm) %s; the shift was %s = %.1f mm long (asked 30)  -> %s" % (mm(rel_off), mm(d), (size or 0) * 1000, "PASS" if ok else "FAIL"))
        at, _ = room_of(m, s_off, "mag")
        glide(at, 1.0); time.sleep(1.5)
        print("MAG    back at the well: magazine state %s" % evp.fresh_state().get("mag"))
    finally:
        if os.path.exists(MAGTUNE): os.remove(MAGTUNE)
        if had: shutil.move(MAGTUNE + ".before-proof", MAGTUNE)
        pup("set", "lg=0"); time.sleep(0.4)
        pup("hold", "village"); time.sleep(1.0)

def t_show(m):
    pup("hold", "village"); time.sleep(0.8)
    before = evp.fresh_state()
    had = open(SAID).read() if os.path.exists(SAID) else None
    try:
        for _ in range(8):                           # the app's file, fresh for 3 s
            write(SAID, {"puppet": False, "fly": False, "lg": False, "move": "", "zone": "", "step": 0, "cmd": "", "cmd_seq": 0,
                         "show_spot": {"hand": "l", "spot": "magazine"}})
            time.sleep(0.4)
        s = evp.fresh_state(0.3)
        ok = s.get("lspot") == "magazine" and "magazine" in (s.get("lpose") or "")
        print("SHOW   the hand by the side, the app shows 'magazine': spot '%s' pose '%s' (before: '%s' / '%s')  -> %s" % (
            s.get("lspot"), s.get("lpose"), before.get("lspot"), before.get("lpose"), "PASS" if ok else "FAIL"))
    finally:
        if had is not None: open(SAID, "w").write(had)
        time.sleep(2.6)
        s = evp.fresh_state()
        print("SHOW   the app gone: spot '%s' pose '%s'" % (s.get("lspot"), s.get("lpose")))

if __name__ == "__main__":
    which = sys.argv[1:] or ["free", "near", "hold", "mag", "show"]
    # 2027-01-01: the room measured with the LEFT HAND (rackround.hand_map): evp.room_map() moves the pretend head, and in some runs
    # the camera does not follow it, so its turn is noise (seen again today: the hand went half a metre wrong)
    import rackround
    m = rackround.hand_map()
    for w in which: {"free": t_free, "near": t_near, "hold": t_hold, "mag": t_mag, "show": t_show}[w](m)
