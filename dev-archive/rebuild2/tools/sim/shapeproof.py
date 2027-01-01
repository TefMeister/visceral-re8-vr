"""shapeproof.py -- RE8-370 / RE8-369 (2027-01-01), zones shaped with nodes and the grip animation zone, proven in the game with
the LEMI on the pretend headset:

    held      a hand 7 cm ALONG the slide is in a two-node slide zone, and LG takes the slide there; a plain sphere as thick
              does not reach it (tried before and after: off, on, off); 7 cm BESIDE the slide is in neither
    anim      the robot's real left hand in the slide's grip animation zone but OUTSIDE its grip zone: the approach plays by
              how deep the hand is in the animation zone (0.1, 0.5, 1.0), the drawn hand shifted by the move's key times the
              depth, the fingers' spot "ready at slide"; with the animation zone taken out again the same places do nothing
    app       the app's HAND APPROACH on that row: the hand walks from the animation zone's edge to its middle (the part's
              joint), not from the grip zone's

    plain     a row with no nodes and no animation zone: the approach's depth is the sum it always was, read in the sphere
    python shapeproof.py [held anim plain app]      (none named = all, in that order)
Needs puppet.py run and evp.py run, the game in play with the LEMI (robot_boot_slot.sh church-lemi), the plugin from the build that
took the shape maths in. zones.json and tracks.json are copied away first and PUT BACK AS THEY WERE at the end (their hashes are
printed). Never touches the real mouse or keyboard.
"""
import hashlib, json, os, shutil, subprocess, sys, time
HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
import evp, partproof as P, rackround as R

ZONES = os.path.join(evp.DATA, "zones.json")
TRACKS = os.path.join(evp.DATA, "tracks.json")
ZSTATE = os.path.join(evp.DATA, "zones_state.json")
C2T = os.path.join(evp.DATA, "puppet-learned.txt")
GUN = "3046"                                     # the LEMI
NODE_R, NODE_Z, ALONG = 0.03, 0.06, 0.07         # the two nodes: 3 cm thick, 6 cm either side of the zone's middle; the hand 7 cm along
ANIM_R = 0.12                                    # the animation zone: one node, 12 cm, about the slide's joint
KEY = {"pos": [0.0, 0.02, 0.0], "rot": [0, 0, 20]}   # the test move's last key (handtuneproof.py's)
results = []

def check(ok, what, seen=""):
    results.append(bool(ok))
    print("%s  %s%s" % ("PASS" if ok else "FAIL", what, "   [%s]" % (seen,) if seen != "" else ""))

def pup(*a): subprocess.run([sys.executable, os.path.join(HERE, "puppet.py")] + list(a), capture_output=True)
def sha(path): return hashlib.sha256(open(path, "rb").read()).hexdigest()[:12]
def qrot(q, v):
    x, y, z, w = q
    tx, ty, tz = 2 * (y * v[2] - z * v[1]), 2 * (z * v[0] - x * v[2]), 2 * (x * v[1] - y * v[0])
    return [v[0] + w * tx + (y * tz - z * ty), v[1] + w * ty + (z * tx - x * tz), v[2] + w * tz + (x * ty - y * tx)]
def add(a, b): return [a[i] + b[i] for i in range(3)]
def sub(a, b): return [a[i] - b[i] for i in range(3)]
def size(v): return sum(x * x for x in v) ** 0.5
def mm(v): return "none" if v is None else " ".join("%7.1f" % (x * 1000) for x in v)
def write(path, obj):
    tmp = path + ".proof"
    json.dump(obj, open(tmp, "w"))
    for _ in range(50):
        try: os.replace(tmp, path); return
        except PermissionError: time.sleep(0.01)
def zstate():
    for _ in range(40):
        try: return json.load(open(ZSTATE))
        except Exception: time.sleep(0.03)
    return {}
def zone(s, row): return next((z for z in s.get("zones", []) if z["id"] == row), None)
def hand_cm(): return next((z["hand_cm"] for z in zstate().get("zones", []) if z["key"] == "slide"), None)
def in_gun_point(s, w): return P.qrot_inv(s["gun_w"][3:7], sub(w, s["gun_w"][:3]))
def c2t():
    words = open(C2T).read().split()
    return [float(x) for x in words[1:4]]

def slide_file(before, **slide):
    """zones.json as it was, with the LEMI's slide row changed and its other rows off (so only the slide can take the hand)"""
    t = json.loads(json.dumps(before))
    g = t.setdefault(GUN, {})
    for row in ("slide-left", "mag", "mag-hc", "grip"): g.setdefault(row, {})["on"] = False
    row = dict(g.get("slide", {}))
    for k in ("nodes", "links", "anim", "anim_links", "len", "axis"): row.pop(k, None)
    row.update(slide)
    g["slide"] = row
    write(ZONES, t)
    time.sleep(1.0)

TWO = {"nodes": [{"x": 0, "y": 0, "z": -NODE_Z, "r": NODE_R}, {"x": 0, "y": 0, "z": NODE_Z, "r": NODE_R}], "links": [[0, 1]]}

def app_hand_at(s, off):
    """the app's hand with its measuring point at the slide zone's middle + off (the gun's axes); turned as the gun is"""
    mid = in_gun_point(s, zone(s, "part")["w"])
    p = sub(add(mid, off), c2t())                 # the hand's target: its point sits c2t from it (the target's own axes = the gun's here)
    subprocess.run([sys.executable, os.path.join(HERE, "evp.py"), "set", "puppet=1", "lg=0", "zone=", "move=", "step=0",
                    "pose=%.5f,%.5f,%.5f,0,0,0,1" % tuple(p)], capture_output=True)
    time.sleep(1.2)
def evp_set(*a): subprocess.run([sys.executable, os.path.join(HERE, "evp.py"), "set"] + list(a), capture_output=True); time.sleep(0.9)

def t_held(before, m):
    def look(tag, off, lg=False):
        app_hand_at(evp.fresh_state(0.3), off)
        if lg: evp_set("lg=1")
        s, d = evp.fresh_state(0.7), hand_cm()
        z = zone(s, "part") or {}
        print("HELD   %-26s hand %s cm from the zone's line, size %.1f cm, nodes %s | spot '%s' dock %s" % (tag, d, z.get("r", 0) * 100, z.get("nodes"), s.get("lspot"), s.get("dock")))
        if lg: evp_set("lg=0")
        return s, d
    along, beside = [0, 0, ALONG], [ALONG, 0, 0]
    slide_file(before, r=NODE_R)
    s, d = look("a 3 cm sphere, 7 cm along", along, lg=True)
    check(d is not None and abs(d - ALONG * 100) < 0.6 and s.get("dock") == 0 and s.get("lspot") != "ready at slide",
          "a plain 3 cm sphere: a hand 7 cm along the slide is 7 cm from its middle, not in it, and LG takes nothing", (d, s.get("lspot"), s.get("dock")))
    s, d = look("the sphere, 2 cm along", [0, 0, 0.02])
    check(d is not None and abs(d - 2.0) < 0.6 and s.get("lspot") == "ready at slide", "... and 2 cm from its middle the hand is in it, as ever (a row with no nodes)", (d, s.get("lspot")))
    slide_file(before, r=NODE_R, **TWO)
    s, d = look("two nodes, 7 cm along", along)
    z = zone(s, "part") or {}
    check(z.get("nodes") == 2 and z.get("onpart") is True and len(z.get("at", [])) == 3, "two linked nodes in zones.json: the game says it took both, and where the row stands on its part", z)
    check(d is not None and abs(d - (ALONG - NODE_Z) * 100) < 0.6 and s.get("lspot") == "ready at slide",
          "the SAME hand, 7 cm along: now 1 cm from the zone's line and IN the zone (the fingers' spot is 'ready at slide')", (d, s.get("lspot")))
    s, d = look("two nodes, 7 cm along, LG", along, lg=True)
    check(s.get("dock") == 2, "and LG takes the slide there", s.get("dock"))
    s, d = look("two nodes, 7 cm beside", beside, lg=True)
    check(d is not None and d > 5.0 and s.get("dock") == 0 and s.get("lspot") != "ready at slide", "7 cm BESIDE the slide: not in the zone, LG takes nothing", (d, s.get("lspot"), s.get("dock")))
    slide_file(before, r=NODE_R)
    s, d = look("the sphere again", along, lg=True)
    check(d is not None and abs(d - ALONG * 100) < 0.6 and s.get("dock") == 0, "the nodes taken out again: the hand 7 cm along is out of the sphere again (off, on, off)", (d, s.get("dock")))
    evp_set("puppet=0", "pose=", "lg=0")

def t_anim(before, m):
    spots = [0.9, 0.5, 0.0]                        # how far out from the slide's joint, in animation zone sizes, toward the gun's +x
    def run(tag):
        out = []
        for k in spots:
            s = evp.fresh_state(0.3)
            z = zone(s, "part")
            joint = sub(z["w"], qrot(s["gun_w"][3:7], z.get("at", [0, 0, 0])))      # the part's joint: the row's middle less its own offset
            at = evp.to_room(m, add(joint, qrot(s["gun_w"][3:7], [ANIM_R * k, 0, 0])))
            pup("glide", "left", "%.4f,%.4f,%.4f" % tuple(at), "0.6"); time.sleep(1.1)
            st = evp.fresh_state(0.7)
            near = st.get("near") or {}
            out.append((P.in_gun(st, "lhand_w"), near, st.get("lspot"), hand_cm()))
            print("ANIM   %-12s %.1f sizes out: depth %s read in '%s' row '%s' wrote %s shift %s | spot '%s' | %s cm from the grip zone's line" % (
                tag, k, near.get("depth"), near.get("in"), near.get("row"), near.get("wrote"), near.get("shift"), st.get("lspot"), out[-1][3]))
        return out
    tracks = json.load(open(TRACKS))
    no_move = json.loads(json.dumps(tracks)); no_move.get(GUN, {}).pop("near-part", None)
    with_move = json.loads(json.dumps(no_move)); with_move.setdefault(GUN, {})["near-part"] = {"steps": 60, "keys": [{"at": 0, "pos": [0, 0, 0]}, dict(at=60, **KEY)]}
    shaped = dict(r=NODE_R, anim=[{"x": 0, "y": 0, "z": 0, "r": ANIM_R}], anim_links=[], **TWO)
    slide_file(before, **shaped)
    write(TRACKS, no_move); time.sleep(1.2)
    base = run("no move")
    write(TRACKS, with_move); time.sleep(1.2)
    got = run("with move")
    z = zone(evp.fresh_state(0.3), "part") or {}
    check(z.get("anim") is True and z.get("nodes") == 2, "the game says the row has its animation zone (and its two nodes)", z)
    for i, k in enumerate(spots):
        near, want_depth = got[i][1], 1.0 - k
        depth = near.get("depth") or 0.0
        check(near.get("in") == "anim" and near.get("row") == "part" and abs(depth - want_depth) < 0.08,
              "%.0f%% of the way in from the animation zone's edge: the depth is read in the animation zone and is %.2f" % (want_depth * 100, want_depth), (near.get("in"), depth))
        want = [KEY["pos"][j] * depth for j in range(3)]
        d = None if got[i][0] is None or base[i][0] is None else sub(got[i][0], base[i][0])
        err = None if d is None else max(abs(d[j] - want[j]) for j in range(3))
        check(err is not None and err < 0.004 and (near.get("wrote") or depth < 0.02), "... and the drawn hand is shifted by the move's key times that depth (%s mm)" % mm(want), mm(d))
    out_of_grip = [i for i, k in enumerate(spots) if got[i][3] is not None and got[i][3] > NODE_R * 100 + 0.5]
    check(len(out_of_grip) >= 1 and all(got[i][2] == "ready at slide" for i in out_of_grip),
          "where the hand is in the animation zone but OUTSIDE the grip zone, the fingers' spot is already 'ready at slide'", [(spots[i], got[i][3], got[i][2]) for i in range(len(spots))])
    # the animation zone out again: the same places, the grip zone's nodes still there
    slide_file(before, r=NODE_R, **TWO)
    gone = run("no anim zone")
    check(all((gone[i][1].get("in") or "") != "anim" for i in range(len(spots))) and all((gone[i][1].get("row") or "") == "" for i in out_of_grip),
          "the animation zone taken out: outside the grip zone the same places play nothing (the edge is the grip zone's again)", [(g[1].get("in"), g[1].get("row"), g[1].get("depth")) for g in gone])
    pup("hold", "village"); time.sleep(1.0)

def t_plain(before, m):
    """a row with NO nodes and no animation zone: the approach's depth is the sum it always was (1 - distance / size, from the zone's middle)"""
    tracks = json.load(open(TRACKS))
    tracks.setdefault(GUN, {})["near-part"] = {"steps": 60, "keys": [{"at": 0, "pos": [0, 0, 0]}, dict(at=60, **KEY)]}
    write(TRACKS, tracks)
    slide_file(before)                             # the slide's row as Tefa's file has it (a sphere), the other rows off
    s = evp.fresh_state(0.5)
    z = zone(s, "part")
    check(z.get("nodes") == 1 and z.get("anim") is False, "the slide's row as the file has it: a plain sphere, %.0f mm (the game says one node, no animation zone)" % (z["r"] * 1000), z)
    for k in (0.5, 0.25, 0.0):
        s = evp.fresh_state(0.3)
        z = zone(s, "part")
        at = evp.to_room(m, add(z["w"], qrot(s["gun_w"][3:7], [z["r"] * k, 0, 0])))
        pup("glide", "left", "%.4f,%.4f,%.4f" % tuple(at), "0.6"); time.sleep(1.1)
        st = evp.fresh_state(0.7)
        near = st.get("near") or {}
        print("PLAIN  %.2f sizes out from the zone's middle: depth %s read in '%s' row '%s' wrote %s shift %s | spot '%s'" % (k, near.get("depth"), near.get("in"), near.get("row"), near.get("wrote"), near.get("shift"), st.get("lspot")))
        depth = near.get("depth") or 0.0
        check(near.get("in") == "ball" and near.get("row") == "part" and abs(depth - (1 - k)) < 0.08 and all(abs((near.get("shift") or [9, 9, 9])[j] - KEY["pos"][j] * depth) < 0.0005 for j in range(3)),
              "a plain sphere, %.0f%% of the way in: the depth is the old sum's (%.2f), read in the sphere, the key's shift times it" % ((1 - k) * 100, 1 - k), (near.get("in"), depth, near.get("shift")))
    pup("hold", "village"); time.sleep(1.0)

def t_app(before, m):
    tracks = json.load(open(TRACKS))
    # a key that only SHIFTS: a key's turn is about the hand's target, which swings the measuring point round it (2 cm for 20 degrees)
    tracks.setdefault(GUN, {})["near-part"] = {"steps": 60, "keys": [{"at": 0, "pos": [0, 0, 0]}, {"at": 60, "pos": KEY["pos"]}]}
    write(TRACKS, tracks)
    slide_file(before, r=NODE_R, anim=[{"x": 0, "y": 0, "z": 0, "r": ANIM_R}], anim_links=[], **TWO)
    off = c2t()
    for step in (0, 30, 60):
        evp_set("puppet=1", "lg=0", "pose=", "zone=part", "move=near-part", "step=%d" % step)
        s = evp.fresh_state(0.9)
        z, near, t = zone(s, "part"), s.get("near") or {}, s.get("ltarget_gun")
        if not z or not t: check(False, "HAND APPROACH at frame %d: the state has the row and the hand's target" % step, (z, t)); continue
        joint = sub(in_gun_point(s, z["w"]), z.get("at", [0, 0, 0]))
        point = add(t[:3], qrot(t[3:7], off))                       # the hand's measuring point, the gun's axes
        key = [KEY["pos"][j] * step / 60.0 for j in range(3)]
        from_joint = sub(sub(point, joint), key)
        want = ANIM_R * (1 - step / 60.0) * 0.995
        print("APP    frame %2d: the hand's point from the slide's joint, less the key's shift (mm): %s; wanted %.1f along the gun's left | near %s" % (step, mm(from_joint), want * 1000, {k: near.get(k) for k in ("row", "in", "depth")}))
        check(abs(from_joint[0] - want) < 0.006 and abs(from_joint[1]) < 0.006 and abs(from_joint[2]) < 0.006 and near.get("in") == "app",
              "HAND APPROACH, frame %d of 60: the hand stands %.0f mm from the slide's JOINT (the animation zone's edge is 120 mm out)" % (step, want * 1000), mm(from_joint))
    evp_set("puppet=0", "pose=", "zone=", "move=", "step=0")

if __name__ == "__main__":
    which = [a for a in sys.argv[1:] if a in ("held", "anim", "plain", "app")] or ["held", "anim", "plain", "app"]
    s = evp.fresh_state()
    if s.get("gun") != 3046 or not s.get("hands"): sys.exit("needs the LEMI in hand, in play (gun %s, hands %s)" % (s.get("gun"), s.get("hands")))
    if "at" not in (zone(s, "part") or {}): sys.exit("this plugin build does not say its rows' shapes (no \"at\"): install the build that took the shape maths in")
    # the room in the game world, measured with the LEFT HAND (rackround.hand_map): evp.room_map() moves the pretend head, and in
    # some runs the camera does not follow it (went 0.000 m: its turn is then noise and the hand goes half a metre wrong; seen here)
    m = R.hand_map() if "anim" in which or "plain" in which else {}
    keep = {p: p + ".before-shapeproof" for p in (ZONES, TRACKS)}
    was = {p: sha(p) for p in keep}
    for p, k in keep.items(): shutil.copy2(p, k)
    before = json.load(open(ZONES))
    try:
        for w in which: {"held": t_held, "anim": t_anim, "plain": t_plain, "app": t_app}[w](before, m)
    finally:
        evp_set("puppet=0", "pose=", "zone=", "move=", "step=0", "lg=0")
        pup("hold", "village")
        for p, k in keep.items(): shutil.copy2(k, p); os.remove(k)
        print("put back: zones.json %s, tracks.json %s" % tuple("the same (%s)" % was[p] if sha(p) == was[p] else "CHANGED (%s, was %s)" % (sha(p), was[p]) for p in (ZONES, TRACKS)))
    print("\n%d PASS, %d FAIL" % (sum(results), len(results) - sum(results)))
    sys.exit(0 if all(results) else 1)
