"""zoneround.py -- 2026-12-26 (the EVP test job, gaps G1 G2 G5 G6 G9 of engine-research/inbox/2026-12-26-reader-evp-zone-procedures.md):
EVERY GRIP ZONE OF A GUN, FROM OUTSIDE IN, by the robot's own left hand. For each row the gun has (zones_state.json, the fitted ones):
  edge      the palm starts about r + 6 cm outside on a straight line through the zone's middle and walks in (1 cm steps, 0.5 cm near
            the edge); the distance the game itself measures (zones_state hand_cm) is read at every step with evp_state lspot.
            PASS = the zone woke ("ready at <part>") within EDGE_TOL_CM of its edge.
  dock      LG pressed inside: dock and zones_state spot as that row's, the log's "leftgrip: LG took the ...".
  function  that zone's job: a rack with a rack due (part, slide-left), the pump, the magazine out and in by the robot's own hand with
            the well's edge measured by the magazine, the front grip's hold, a shell in at the port, the breech guns by breechround.py.
  letgo     LG up: dock 0 and the log's let-go line; the hand back outside: lspot no longer that zone's.
One line per gun x row x stage, tab-separated: gun, row, stage, PASS / FAIL / SKIP, numbers. A table at the end.

    python zoneround.py <name> [--out file]     one gun (names below; `--dry all` lists them)
    python zoneround.py all [--out file]        the 15 guns with zones, one after the other
    python zoneround.py --dry <name|all>        only the plan, from the installed zones.json and the gun table: no game needed

Needs Village in play on the OpenXR Simulator (robot_boot_slot.sh church-lemi), puppet.py run and evp.py run going, the EVP app CLOSED.
Tefa's learned-hold files are kept and put back (F-507). Never touches the real mouse or keyboard. NOT RUN YET when written (the reader
may not launch the game): every [assumption] is listed in the hand-over note beside this file's report.
"""
import json, math, os, sys, time

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)

# ---- the named numbers --------------------------------------------------------------------------------------------------
START_OUT_M = 0.06        # the palm starts this far outside the zone's edge
STEP_M = 0.01             # the walk in
FINE_STEP_M = 0.005       # ... within FINE_BAND_M of the edge
FINE_BAND_M = 0.015
WALK_PAST_M = 0.03        # the walk goes on this far inside the edge before it gives up
DEEPER_M = 0.015          # after the wake: this much further in before LG (never a press on the very edge)
EDGE_TOL_CM = 1.5         # PASS: woke no deeper than this inside its edge ...
EDGE_EARLY_CM = 0.3       # ... and no further outside it than this (one reading's rounding)
CAL_OUT_M = 0.25          # the palm's place against the robot's command is measured this far to the gun's left of a zone
CAL_ARM_M = 0.08          # ... at points this far apart
CAL_RMS_CM = 1.0          # a fit worse than this is not believed (the wrist is used instead)
GLIDE_S = 0.15            # one step of the hand
FRESH_S = 1.6             # how long two fresh writes of both state files are waited for (they are written 4 x a second)
DOCK_S = 2.0              # LG pressed: the dock must show within this
LETGO_S = 2.0
GUN_S = 10.0              # a gun asked for must be in the hand within this
PULL_STEP_M = 0.03        # a rack / pump pull, one step back along the gun
PULL_STEPS = 7
PULL_FULL = 0.85          # rack.h FULL: pulled this far counts
MAG_STEP_M = 0.02         # the magazine pulled down, one step
MAG_PULL_STEPS = 10
WELL_CLEAR_M = 0.09       # the magazine is taken this far outside the well before it walks back in (the mod wants r + 3 cm)
PORT_SLOW_M = 0.08        # the shell this near the port: steps of STEP_M only
HOLD_NUDGE_M = 0.04       # the front grip's hold: the controller moved this far; the docked hand must stay
HOLD_STAY_CM = 1.5
HEAD_Y = 1.7              # puppet.py's head height its hands are written against
OLD_POUCH = [-0.20, 1.08, -0.02]   # the other scripts' pouch point, used only when reload.txt cannot be read
STATE_KEY = {"part": "slide"}      # zones_state.json's key of a row (the others are the same word)
DOCK_NO = {"grip": 1, "part": 2, "slide-left": 3, "mag": 4, "mag-hc": 5}
AREA = {"part": "slide", "slide-left": "slide from the left", "mag": "magazine", "mag-hc": "magazine", "grip": "front grip"}   # handpose.cpp area_name

# ---- the guns (gun.cpp KINDS; item ids: gunsurvey.py) ---------------------------------------------------------------------
# kind: pistol (magazine, slide), bolt (F2), long (magazine, charging handle), pump, break (GM 79), gate (Wolfsbane), drum (Handcannon)
GUNS = [("LEMI", 97158149, 3046, "pistol"), ("M1911", 2735256250, 3040, "pistol"), ("V61", 1157345091, 3047, "pistol"),
        ("USM-AI", 3132227914, 3124, "pistol"), ("STAKE", 3875003266, 3050, "pistol"), ("Samurai", 949611560, 3122, "pistol"),
        ("F2", 4186049118, 3042, "bolt"), ("WCX", 3003110346, 3049, "long"), ("Dragoon", 2146816802, 3125, "long"),
        ("SYG-12", 241847407, 3048, "long"), ("W870", 738899953, 3021, "pump"), ("M1897", 2838037082, 3036, "pump"),
        ("GM79", 2576167331, 3023, "break"), ("Wolfsbane", 331140406, 3008, "gate"), ("Handcannon", 634755339, 3116, "drum")]
BREECH = {"break": "gm79", "gate": "wolfsbane", "drum": "handcannon"}          # breechround.py's names
EXPECTED = {"pistol": ["mag", "well", "part", "slide-left"], "bolt": ["mag", "well", "part", "grip"], "long": ["mag", "well", "part", "grip"],
            "pump": ["grip"], "break": ["part", "grip", "well"], "gate": ["part", "well"], "drum": ["part"]}
# the side the palm comes from, the gun's own axes (+x its left, +y up, +z to the muzzle); the first whose last 3 cm are no other zone's
S2 = 0.7071
SIDES = {"part": [("the gun's left", (1, 0, 0)), ("above", (0, 1, 0)), ("the gun's right", (-1, 0, 0))],
         "slide-left": [("the gun's left", (1, 0, 0)), ("above-left", (S2, S2, 0)), ("above", (0, 1, 0))],
         "mag": [("below", (0, -1, 0)), ("below-left", (S2, -S2, 0)), ("the gun's left", (1, 0, 0))],
         "mag-hc": [("below", (0, -1, 0)), ("below-left", (S2, -S2, 0)), ("the gun's left", (1, 0, 0))],
         "grip": [("the gun's left", (1, 0, 0)), ("below", (0, -1, 0)), ("below-left", (S2, -S2, 0))]}
RECIPE = {("pistol", "mag"): "R-MAG-OUT by the robot's own hand, the well's edge by the magazine, R-MAG-IN",
          ("pistol", "part"): "a rack made due (B drop, RT, pouch, well), then R-RACK",
          ("pistol", "slide-left"): "a rack made due again, then R-RACKL",
          ("bolt", "part"): "a rack made due, then R-RACK with the bolt (it lifts first)",
          ("long", "part"): "a rack made due, then R-RACK",
          ("bolt", "grip"): "the hold: the controller moved 4 cm, the docked hand must stay",
          ("long", "grip"): "the hold: the controller moved 4 cm, the docked hand must stay",
          ("pump", "grip"): "R-PUMP: a shot, the pump back and forward, not due any more",
          ("break", "part"): "dock only here; the barrel's work: breechround.gm79",
          ("break", "grip"): "dock only here; the barrel's work: breechround.gm79",
          ("gate", "part"): "the drum taken with the cover SHUT: the hold (G9); the cover's work: breechround.wolfsbane",
          ("drum", "part"): "dock only here; the drum's work: breechround.handcannon"}
RECIPE[("bolt", "mag")] = RECIPE[("long", "mag")] = RECIPE[("pistol", "mag")]

DATA_FALLBACK = r"C:\Steam\steamapps\common\Resident Evil Village BIOHAZARD VILLAGE\reframework\data\visceral_re8"   # evp.py's DATA


# ---- the plan from the files alone (leftgrip.cpp zone_of, reload.cpp place_well, breech.cpp, gateload.cpp) -------------------
def read_json(path):
    try:
        with open(path, encoding="utf-8-sig") as f: return json.load(f)
    except Exception: return {}

def read_numbers(path):
    out = []
    try:
        for word in open(path, encoding="utf-8").read().split():
            try: out.append(float(word))
            except ValueError: break
    except OSError: pass
    return out

def static_rows(kind, number, zones, reload_cm):
    """the rows the mod should list for this gun and each one's numbers, worked out as leftgrip.cpp does"""
    breech = kind in BREECH
    layers = [str(number)] if breech else ["default", str(number)]
    built = {"part": 14.0 if kind in ("pistol", "bolt", "long") else 10.0 if kind == "break" else 8.0 if breech else 0.0,
             "slide-left": 10.0 if kind == "pistol" else 0.0, "mag": 12.0 if kind in ("pistol", "bolt", "long") else 0.0,
             "mag-hc": 12.0 if kind in ("pistol", "bolt", "long") else 0.0, "grip": 10.0 if kind in ("bolt", "long", "pump", "break") else 0.0}
    anchor = {"part": {"pump": "-", "break": "the barrel's top (breech.txt top_*)", "gate": "the Cylinder joint", "drum": "the Cylinder joint"}.get(kind, "the part's joint (Slide / Handle / Lever)"),
              "slide-left": "the part's joint", "mag": "the Magazine joint", "mag-hc": "the Magazine joint",
              "grip": "the pump's joint, or its kept hold" if kind == "pump" else "its kept hold" if kind == "break" else "40 % to the muzzle, or its kept hold"}
    rows = []
    for row in ("mag", "mag-hc", "part", "slide-left", "grip"):
        z = {"r": built[row] / 100.0, "x": 0.0, "y": 0.0, "z": 0.0, "len": 0.0, "axis": "z"}
        on, own_on = True, False
        for name in (["mag", "mag-hc"] if row == "mag-hc" else [STATE_KEY.get(row, row)]):
            for layer in layers:
                e = (zones.get(layer) or {}).get(name)
                if not isinstance(e, dict): continue
                for k in ("x", "y", "z", "r", "len"):
                    if isinstance(e.get(k), (int, float)): z[k] = float(e[k])
                if e.get("axis") in ("x", "y", "z"): z["axis"] = e["axis"]
                if isinstance(e.get("on"), bool):
                    on = e["on"]
                    if layer == str(number) and name == STATE_KEY.get(row, row): own_on = e["on"]
        if built[row] <= 0.0 and not own_on: on = False
        if z["r"] <= 0.0: on = False
        if not on: continue
        rows.append({"row": row, "r_cm": z["r"] * 100.0, "off_mm": [z["x"] * 1000.0, z["y"] * 1000.0, z["z"] * 1000.0], "len_cm": z["len"] * 100.0,
                     "axis": z["axis"], "anchor": anchor[row], "note": "live only with the custom magazine fitted" if row == "mag-hc" else ""})
    if kind in ("pistol", "bolt", "long", "break", "gate"):
        w = {"x": 0.0, "y": 0.0, "z": 0.0, "r": 0.0}
        seen = False
        for layer in layers:
            e = (zones.get(layer) or {}).get("well")
            if not isinstance(e, dict): continue
            for k in ("x", "y", "z", "r"):
                if isinstance(e.get(k), (int, float)): w[k] = float(e[k]); seen = True
        if kind == "break": r, where = (w["r"] * 100.0 if w["r"] > 0 else 7.0), "the chamber end (vfx_muzzle2); the round at the fingertips is measured"
        elif kind == "gate": r, where = (w["r"] * 100.0 if w["r"] > 0 else 10.0), "the cover's joint + 3 cm back; the RIGHT controller is measured"
        elif seen and w["r"] > 0: r, where = w["r"] * 100.0, "the magazine's seat; the MAGAZINE is measured"
        else: r, where, w = reload_cm, "the magazine's seat (reload.txt's size); the MAGAZINE is measured", {"x": 0.0, "y": 0.0, "z": 0.0}
        rows.append({"row": "well", "r_cm": r, "off_mm": [w["x"] * 1000.0, w["y"] * 1000.0, w["z"] * 1000.0], "len_cm": 0.0, "axis": "z", "anchor": where, "note": ""})
    return rows

def clear_side(row, rows):
    """of the row's sides, the first whose last 3 cm before its edge belong to no other zone ON THE SAME JOINT (part and slide-left
    share the part's joint, so that much is known without the game); None = not known from the files"""
    me = next((r for r in rows if r["row"] == row), None)
    mates = [r for r in rows if r["row"] != row and r["row"] in ("part", "slide-left")] if row in ("part", "slide-left") else []
    if me is None or not mates: return None
    for name, u in SIDES[row]:
        ok = True
        for inside in (0.0, 15.0, 30.0):
            d = me["r_cm"] * 10.0 - inside
            p = [me["off_mm"][i] + u[i] * d for i in range(3)]
            for o in mates:
                do = math.sqrt(sum((p[i] - o["off_mm"][i]) ** 2 for i in range(3)))
                if do <= o["r_cm"] * 10.0 and do < d: ok = False
        if ok: return name
    return "none of them (the other zone is nearer all along)"

def order_of(kind, rows):
    have = [r["row"] for r in rows]
    if kind == "pistol": seq = ["mag", "mag-hc", "part", "slide-left"]
    elif kind in ("bolt", "long"): seq = ["mag", "mag-hc", "part", "grip"]
    elif kind == "pump": seq = ["grip"]
    elif kind == "break": seq = ["part", "grip"]
    else: seq = ["part"]
    return [r for r in seq if r in have] + [r for r in have if r not in seq and r != "well"]

def dry(names, data):
    zones = read_json(os.path.join(data, "zones.json"))
    rl = read_numbers(os.path.join(data, "reload.txt"))
    pouch = pouch_point(data)
    print("zoneround --dry: the plan from %s" % ("the installed zones.json" if zones else "NO zones.json (built-in numbers only)"))
    print("the pouch the robot goes to: room %.2f %.2f %.2f (%s)" % (pouch[0], pouch[1], pouch[2], "reload.txt" if len(rl) >= 6 else "the old fixed point"))
    for name, item, number, kind in GUNS:
        if names and name.lower() not in names: continue
        rows = static_rows(kind, number, zones, rl[0] if rl else 7.0)
        print("== %s\tweapon %d\titem %d\tkind %s" % (name, number, item, kind))
        for r in rows:
            row = r["row"]
            if row == "well":
                how = "no hand walk: " + ("its edge is measured with the magazine, inside the mag row" if kind in ("pistol", "bolt", "long") else "SKIP here, breechround.py works it")
                sides = "-"
            else:
                clear = clear_side(row, rows)
                sides = " | ".join(n for n, _ in SIDES[row]) + (" (clear by the numbers: %s)" % clear if clear else " (which is clear: found live)")
                how = "edge, dock, " + ("letgo, function" if row in ("mag", "mag-hc") else "function, letgo") + ": " + RECIPE.get((kind, "mag" if row == "mag-hc" else row), "dock only")
            print("   %-10s r %5.1f cm\toffset %4.0f %4.0f %4.0f mm\t%s\tfrom: %s\t%s%s" % (
                row, r["r_cm"], r["off_mm"][0], r["off_mm"][1], r["off_mm"][2], r["anchor"], sides, how, ("\t(" + r["note"] + ")") if r["note"] else ""))
        if kind == "pump": print("   %-10s r %5.1f cm\t(shells.txt)\t\tthe shell's own joint or the loading gate\tfrom: the pouch\tR-SHELL: loaded +1, carried -1; the edge = port_d when it starts to slide" % ("port", read_port_cm(data)))
        if kind in BREECH: print("   then: breechround.%s (every one of its checks becomes a line, row \"breech\")" % BREECH[kind])
        print("   order: " + ", ".join(order_of(kind, rows)) + (", port" if kind == "pump" else ""))
        miss = [e for e in EXPECTED[kind] if e not in [r["row"] for r in rows]]
        if miss: print("   EXPECTED BUT NOT IN THE FILES' PLAN: " + ", ".join(miss))

def pouch_point(data):
    v = read_numbers(os.path.join(data, "reload.txt"))
    return [v[2] / 100.0, HEAD_Y + v[3] / 100.0, -v[4] / 100.0] if len(v) >= 6 else list(OLD_POUCH)

def read_port_cm(data):
    v = []
    try:
        for line in open(os.path.join(data, "shells.txt"), encoding="utf-8"):
            if line.startswith("#"): continue
            for word in line.split():
                try: v.append(float(word))
                except ValueError: pass
    except OSError: pass
    return v[6] if len(v) >= 7 else 5.0


# ---- the live run ------------------------------------------------------------------------------------------------------------
evp = M = R = B = None
OUT_FILE = None
LINES = []

def load_helpers():
    global evp, M, R, B
    import evp as _evp, maground as _M, rackround as _R, breechround as _B
    evp, M, R, B = _evp, _M, _R, _B

def emit(gun, row, stage, verdict, numbers):
    line = "\t".join([gun, row, stage, verdict, numbers])
    LINES.append((gun, row, stage, verdict))
    print(line, flush=True)
    if OUT_FILE:
        with open(OUT_FILE, "a", encoding="utf-8") as f: f.write(line + "\n")

class Log:
    """the mod's own lines since a point of the log, without reading the whole file each time"""
    def __init__(self): self.at = os.path.getsize(R.LOG) if os.path.exists(R.LOG) else 0
    def since(self, *words):
        out = []
        try:
            with open(R.LOG, "rb") as f:
                f.seek(self.at)
                for l in f.read().split(b"\n"):
                    if any(w.encode() in l for w in words): out.append(l.decode("utf-8", "replace").split("[visceral-re8] ")[-1].strip()[:200])
        except OSError: pass
        return out

def zstate_path(): return os.path.join(evp.DATA, "zones_state.json")
def read_zstate():
    for _ in range(40):
        try: return json.load(open(zstate_path()))
        except Exception: time.sleep(0.03)
    return {}

def both(after=None, writes=2):
    """both state files as written `writes` times after `after` (now): the hand has settled by the second write"""
    after = time.time() if after is None else after
    end, seen, last = time.time() + FRESH_S, 0, 0.0
    while time.time() < end:
        try: a, b = os.path.getmtime(evp.STATE), os.path.getmtime(zstate_path())
        except OSError: time.sleep(0.03); continue
        t = min(a, b)
        if t > after and t != last: last = t; seen += 1
        if seen >= writes: break
        time.sleep(0.03)
    z = read_zstate()
    return evp.state(), {e.get("key"): e for e in z.get("zones", [])}, z

def wait_for(pred, seconds):
    """the state file polled until pred(state) or the deadline; (ok, the last state)"""
    end, s = time.time() + seconds, {}
    while time.time() < end:
        s = evp.state()
        try:
            if pred(s): return True, s
        except Exception: pass
        time.sleep(0.08)
    return False, s

def left_cmd(): return list(B.cmd()["left"][:3])
def move(p, secs=GLIDE_S):
    R.pup("glide", "left", "%.4f,%.4f,%.4f" % tuple(p), "%.2f" % secs)
    return time.time()
def unit(v):
    n = math.sqrt(sum(x * x for x in v)) or 1.0
    return [x / n for x in v]
def plus(a, b, k=1.0): return [a[i] + b[i] * k for i in range(3)]
def zone_of(s, row): return next((z for z in s.get("zones", []) if z.get("id") == row), None)
def tall(s, row, way):
    """how much further out a STRETCHED zone's edge lies along `way` (the gun's own axes) than its r: half its "len" (zones.json), 0 for a ball.
    2026-12-29: without it the LEMI's 13 cm tall magazine zone was "left" 0.5 cm inside its own edge, and the let-go check failed for nothing."""
    try: z = (json.load(open(os.path.join(evp.DATA, "zones.json"), encoding="utf-8")).get(str(s.get("gun"))) or {}).get(row) or {}
    except (OSError, ValueError): return 0.0
    return 0.5 * float(z.get("len") or 0.0) * abs(unit(list(way))["xyz".index(z.get("axis", "y"))])
def part(s): return s.get("part") or {}
def rack(s): return s.get("rack") or {}
def magst(s): return (s.get("mag") or 0) % 10
def buttons_up(): R.pup("set", "lg=0", "lt=0", "rg=0", "rt=0", "b=0")

def give(item, number):
    B.tell("gun:%d" % item)
    R.pup("hold", "village")
    ok, s = wait_for(lambda s: s.get("gun") == number and s.get("gun_w"), GUN_S)
    if ok: wait_for(lambda s: len(s.get("zones", [])) > 0, 3.0)      # the draw settles, the zones are placed
    return ok

def solve3(a, b):
    """least squares of a (n x 3) q = b by the normal equations; None when it cannot be solved"""
    m = [[sum(r[i] * r[j] for r in a) for j in range(3)] + [sum(r[i] * y for r, y in zip(a, b))] for i in range(3)]
    for i in range(3):
        p = max(range(i, 3), key=lambda k: abs(m[k][i]))
        if abs(m[p][i]) < 1e-9: return None
        m[i], m[p] = m[p], m[i]
        for k in range(3):
            if k != i:
                f = m[k][i] / m[i][i]
                m[k] = [m[k][j] - f * m[i][j] for j in range(4)]
    return [m[i][3] / m[i][i] for i in range(3)]

def palm_offset(m, rows_live):
    """where the PALM (what the zones measure) sits against the robot's left command, in the room: palm = command + o. Found from
    the game's own distances to one zone at six commanded points well outside it. Falls back to the wrist (lhand_w)."""
    ref = next((r for r in rows_live if r not in ("well",)), None)
    s, zs, _ = both()
    wrist = plus(evp.to_room(m, s["lhand_w"][:3]), left_cmd(), -1.0) if s.get("lhand_w") else [0.0, 0.0, 0.0]
    if ref is None: return wrist, "the wrist (no zone to measure by)"
    z = zone_of(s, ref)
    if z is None: return wrist, "the wrist (the zone has no place)"
    c = evp.to_room(m, z["w"])
    base = plus(c, B.gun_way(m, [1, 0, 0]), CAL_OUT_M)
    pts, ds = [], []
    for e in ([0, 0, 0], [CAL_ARM_M, 0, 0], [0, CAL_ARM_M, 0], [0, 0, CAL_ARM_M], [-CAL_ARM_M, -CAL_ARM_M, 0], [0, CAL_ARM_M, -CAL_ARM_M]):
        p = plus(base, e)
        t = move(p, 0.3)
        s, zs, _ = both(t)
        d = (zs.get(STATE_KEY.get(ref, ref)) or {}).get("hand_cm", -1)
        zn = zone_of(s, ref)
        if d is None or d < 0 or zn is None: continue
        cn = evp.to_room(m, zn["w"])
        pts.append([p[i] - cn[i] for i in range(3)]); ds.append(d / 100.0)
    if len(pts) < 5: return wrist, "the wrist (the game gave no distance at the measuring points)"
    a = [[2.0 * (pts[i][k] - pts[0][k]) for k in range(3)] for i in range(1, len(pts))]
    b = [ds[i] ** 2 - ds[0] ** 2 - sum(x * x for x in pts[i]) + sum(x * x for x in pts[0]) for i in range(1, len(pts))]
    o = solve3(a, b)
    if o is None: return wrist, "the wrist (the measuring points could not be solved)"
    rms = math.sqrt(sum((math.sqrt(sum((pts[i][k] + o[k]) ** 2 for k in range(3))) - ds[i]) ** 2 for i in range(len(pts))) / len(pts)) * 100.0
    if rms > CAL_RMS_CM: return wrist, "the wrist (the palm fit was %.1f cm off)" % rms
    return o, "the palm, fitted to %.1f cm (it sits %.0f %.0f %.0f mm from the command)" % (rms, o[0] * 1000, o[1] * 1000, o[2] * 1000)

def pick_side(m, s, row):
    """the first side whose last 3 cm before the edge are nobody else's, by the zones as placed now"""
    me = zone_of(s, row)
    for name, u in SIDES[row]:
        w = R.qrot(s["gun_w"][3:7], list(u))
        ok = True
        for inside in (0.0, 0.015, 0.03):
            d = me["r"] + tall(s, row, u) - inside
            p = [me["w"][i] + w[i] * d for i in range(3)]
            for o in s.get("zones", []):
                if o["id"] in (row, "well") or not o.get("fitted", True): continue
                do = evp.dist(p, o["w"])
                if do <= o["r"] and do < me["r"] - inside: ok = False
        if ok: return name, unit(B.gun_way(m, list(u))), u
    name, u = SIDES[row][0]
    return name + " (NO side is clear: another zone is nearer all along)", unit(B.gun_way(m, list(u))), u

def edge(gun, row, m, o):
    """the walk in. Returns (the command where it was awake and a little inside, the start command) or (None, start)."""
    key, want = STATE_KEY.get(row, row), "ready at " + AREA[row]
    s, zs, _ = both()
    z = zone_of(s, row)
    if z is None: emit(gun, row, "edge", "FAIL", "the row has no place in evp_state zones"); return None, None
    side, u, way = pick_side(m, s, row)
    r = z["r"] + tall(s, row, way)       # the edge on that side, from the zone's middle
    c = evp.to_room(m, z["w"])
    start = plus(plus(c, u, r + START_OUT_M), o, -1.0)
    t = move(plus(start, u, 0.10), 0.4); t = move(start, 0.3)
    d, prev_h, wake, others, silent, trail, at = r + START_OUT_M, None, None, [], True, [], None
    while d > max(0.0, r - WALK_PAST_M):
        s, zs, _ = both(t)
        zn = zone_of(s, row) or z
        c = evp.to_room(m, zn["w"])
        e = zs.get(key) or {}
        h, rc, spot = e.get("hand_cm", -1), e.get("r_cm", z["r"] * 100.0), s.get("lspot") or ""
        if spot: silent = False
        trail.append("%.1f:%s" % (h, "this" if spot == want else spot[9:] if spot.startswith("ready at ") else spot or "-"))
        if spot.startswith("ready at ") and spot != want and spot not in others: others.append(spot)
        if spot == want:
            wake, at = (h, rc, prev_h), plus(plus(c, u, max(0.0, d - DEEPER_M)), o, -1.0)
            break
        prev_h = h
        d -= FINE_STEP_M if abs(d - r) <= FINE_BAND_M else STEP_M
        t = move(plus(plus(c, u, d), o, -1.0))
    tail = "from %s; walk hand_cm:lspot %s" % (side, " ".join(trail[-8:]))
    if wake is None:
        e = zs.get(key) or {}
        h, rc = e.get("hand_cm", -1), e.get("r_cm", z["r"] * 100.0)
        if silent: emit(gun, row, "edge", "SKIP", "lspot never said anything (the hand poses stood down?): last hand_cm %.1f, r_cm %.1f; %s" % (h, rc, tail))
        elif others and h <= rc: emit(gun, row, "edge", "FAIL", "never woke though inside (hand_cm %.1f, r_cm %.1f); awake instead: %s; %s" % (h, rc, ", ".join(others), tail))
        else: emit(gun, row, "edge", "FAIL", "never woke: the palm got to hand_cm %.1f of r_cm %.1f (pushed away or misplaced?); awake instead: %s; %s" % (h, rc, ", ".join(others) or "nothing", tail))
        return None, start
    h, rc, ph = wake
    ok = h >= 0 and rc - EDGE_TOL_CM <= h <= rc + EDGE_EARLY_CM
    emit(gun, row, "edge", "PASS" if ok else "FAIL", "woke at hand_cm %.1f, r_cm %.1f (%.1f cm inside its edge), the step before %s; woke first on the way: %s; %s" % (
        h, rc, rc - h, "%.1f" % ph if ph is not None else "-", ", ".join(others) or "nothing", tail))
    t = move(at, 0.2)
    s, zs, _ = both(t)
    if (s.get("lspot") or "") != want:           # a little deeper belongs to another zone: back to where it woke
        t = move(plus(at, u, DEEPER_M), 0.2); both(t)
        at = plus(at, u, DEEPER_M)
    return at, start

def dock(gun, row):
    log = Log()
    R.pup("set", "lg=1")
    ok, s = wait_for(lambda s: s.get("dock") == DOCK_NO[row], DOCK_S)
    _, _, z = both()
    took = log.since("leftgrip: LG took the %s of the" % STATE_KEY.get(row, row))
    good = ok and z.get("spot") == DOCK_NO[row] and bool(took)
    emit(gun, row, "dock", "PASS" if good else "FAIL", "dock %s (want %d), zones_state spot %s, lspot '%s', log: %s" % (
        s.get("dock"), DOCK_NO[row], z.get("spot"), s.get("lspot"), took[-1] if took else "NO 'LG took' line"))
    return good

def letgo(gun, row, start):
    log = Log()
    R.pup("set", "lg=0", "lt=0")
    ok, s = wait_for(lambda s: s.get("dock") == 0, LETGO_S)
    said = log.since("leftgrip: the left hand let go of the")
    out = True
    spot = s.get("lspot")
    if start is not None:
        t = move(start, 0.4)
        s, _, _ = both(t)
        spot = s.get("lspot") or ""
        out = spot != "ready at " + AREA[row] and spot != AREA[row]
    good = ok and bool(said) and out
    emit(gun, row, "letgo", "PASS" if good else "FAIL", "dock %s after LG up, log: %s; back outside lspot '%s'" % (s.get("dock"), said[-1] if said else "NO let-go line", spot))

def pull(m, here, bolt=False):
    """LT on the docked part and the controller back along the gun until it is fully pulled; the furthest it got"""
    R.pup("set", "lt=1")
    wait_for(lambda s: part(s).get("by") == "hand", 1.5)
    if bolt: wait_for(lambda s: (part(s).get("turn") or 0.0) >= 0.99, 0.8)     # a bolt lifts first (0.12 s); a pull before that is not counted
    back, best = B.gun_way(m, [0, 0, -PULL_STEP_M]), 0.0
    for n in range(1, PULL_STEPS + 1):
        t = move(plus(here, back, n), 0.3)
        s, _, _ = both(t, 1)
        best = max(best, part(s).get("p") or 0.0)
        if best >= 0.95: break
    return best

def rack_function(gun, row, m, here, bolt=False):
    s = evp.state()
    due, kept = bool(rack(s).get("due")), rack(s).get("kept", 0)
    log = Log()
    best = pull(m, here, bolt)
    R.pup("set", "lt=0")
    ok, s = wait_for(lambda s: not rack(s).get("due") and (part(s).get("p") or 0.0) < 0.1, 3.0)
    said = log.since(" is RACKED:", "partmove: the hand's pull is live")
    move(here, 0.3)
    nums = "rack due before %s (kept %s), pulled to %.2f by '%s' move, due after %s, part p %.2f; log: %s" % (
        due, kept, best, "rack-left" if row == "slide-left" else "rack", rack(s).get("due"), part(s).get("p") or 0.0, " | ".join(said[-2:]) or "nothing")
    if best < PULL_FULL: emit(gun, row, "function", "FAIL", "the part did not come back far enough: " + nums)
    elif not due: emit(gun, row, "function", "SKIP", "the pull works, but no rack was due so no round proves it: " + nums)
    else: emit(gun, row, "function", "PASS" if ok and any("RACKED" in l for l in said) and kept > 0 else "FAIL", nums)

def pump_function(gun, row, m, here):
    s = evp.state()
    sh0 = (s.get("shells") or {}).get("loaded")
    log = Log()
    if not rack(s).get("pump"):
        R.pup("tap", "rt", "0.2")
        wait_for(lambda s: rack(s).get("pump"), 3.0)
    s = evp.state(); due = bool(rack(s).get("pump"))
    best = pull(m, here)
    t = move(here, 0.4)
    R.pup("set", "lt=0")
    ok, s = wait_for(lambda s: not rack(s).get("pump"), 3.0)
    said = log.since(": a shot: its ", " is PUMPED", " is BOLTED", "spent case is thrown now")
    nums = "shells before %s, the pump due after RT %s, pulled to %.2f, due after %s, shells now %s; log: %s" % (
        sh0, due, best, rack(s).get("pump"), (s.get("shells") or {}).get("loaded"), " | ".join(said[-3:]) or "nothing")
    if not due: emit(gun, row, "function", "SKIP" if best >= PULL_FULL else "FAIL", "no shot went off, so no pump was due (no shells?): " + nums)
    else: emit(gun, row, "function", "PASS" if ok and best >= PULL_FULL else "FAIL", nums)

def in_gun(s):
    """the drawn left hand in the gun's own frame (metres), or None"""
    g, h = s.get("gun_w"), s.get("lhand_w")
    if not g or not h: return None
    return R.qrot([-g[3], -g[4], -g[5], g[6]], [h[i] - g[i] for i in range(3)])

def hold_function(gun, row, m, here):
    """the hold: the controller is moved away, the docked hand must stay where it is ON THE GUN (whether or not the gun itself turns
    toward the second hand: the hand is compared in the gun's own frame)"""
    s0 = evp.state()
    t = move(plus(here, B.gun_way(m, [HOLD_NUDGE_M, 0, 0])), 0.3)
    s1, _, _ = both(t)
    t = move(here, 0.3); both(t, 1)
    a, b = in_gun(s0), in_gun(s1)
    hand = math.sqrt(sum((a[i] - b[i]) ** 2 for i in range(3))) * 100.0 if a and b else -1.0
    gunm = evp.dist(s1["gun_w"][:3], s0["gun_w"][:3]) * 100.0 if s0.get("gun_w") and s1.get("gun_w") else -1.0
    ok = s1.get("dock") == DOCK_NO[row] and 0 <= hand <= HOLD_STAY_CM
    emit(gun, row, "function", "PASS" if ok else "FAIL", "the controller moved %.0f cm: dock %s, the drawn hand moved %.1f cm on the gun (must stay under %.1f), the gun itself moved %.1f cm, lspot '%s' (no state key says 'two-handed' beyond dock %d)" % (
        HOLD_NUDGE_M * 100, s1.get("dock"), hand, HOLD_STAY_CM, gunm, s1.get("lspot"), DOCK_NO[row]))

def steer_mag(m, hand, s, gain=1.6):
    w = zone_of(s, "well")
    mr, wr = evp.to_room(m, s["mag_w"][:3]), evp.to_room(m, w["w"])
    return [hand[k] + gain * (wr[k] - mr[k]) for k in range(3)]

def mag_function(gun, row, m, here):
    """the magazine out by the robot's own hand (docked, B, pulled), then back: the well's edge read with the MAGAZINE's distance"""
    R.pup("set", "lg=1")
    ok, s = wait_for(lambda s: s.get("dock") == DOCK_NO[row], DOCK_S)
    if not ok: emit(gun, row, "function", "FAIL", "the hand did not dock again for the magazine (dock %s)" % s.get("dock")); return
    log = Log()
    R.pup("tap", "b", "0.12")
    ok, s = wait_for(lambda s: magst(s) == 1, 2.0)
    if not ok: emit(gun, row, "function", "FAIL", "B tapped under the magazine: state %s, not 1 (released on the hand)" % s.get("mag")); R.pup("set", "lg=0"); return
    down, hand, out_at = B.gun_way(m, [0, -MAG_STEP_M, 0]), list(here), None
    for n in range(1, MAG_PULL_STEPS + 1):
        hand = plus(here, down, n)
        t = move(hand, 0.25)
        s, _, _ = both(t, 1)
        if magst(s) == 2: out_at = n * MAG_STEP_M * 100.0; break
    if out_at is None: emit(gun, row, "function", "FAIL", "pulled %.0f cm down, the magazine is still state %s (not 2)" % (MAG_PULL_STEPS * MAG_STEP_M * 100, s.get("mag"))); R.pup("set", "lg=0"); return
    w = zone_of(s, "well")
    if w is None or not s.get("mag_w"): emit(gun, row, "function", "FAIL", "out at %.0f cm, but no well zone or no magazine place to bring it back by" % out_at); R.pup("set", "lg=0"); return
    for _ in range(10):                                   # clear of the well by r + WELL_CLEAR (the mod arms it at r + 3 cm)
        if evp.dist(s["mag_w"][:3], w["w"]) >= w["r"] + WELL_CLEAR_M: break
        hand = plus(hand, down, 1.5); t = move(hand, 0.25); s, _, _ = both(t, 1)
        w = zone_of(s, "well") or w
    prev, went, trail = None, False, []
    for _ in range(80):                                   # back in, steered by the magazine itself, a step at a time
        s, zs, _ = both(t, 1)
        if magst(s) != 2: went = True; break
        e = zs.get("well") or {}
        d = evp.dist(s["mag_w"][:3], (zone_of(s, "well") or w)["w"])
        prev = (e.get("hand_cm", -1), e.get("r_cm", w["r"] * 100.0), d * 100.0)
        trail.append("%.1f" % prev[0])
        mr, wr = evp.to_room(m, s["mag_w"][:3]), evp.to_room(m, (zone_of(s, "well") or w)["w"])
        step = FINE_STEP_M if abs(d - w["r"]) <= FINE_BAND_M else STEP_M
        hand = plus(hand, unit([wr[k] - mr[k] for k in range(3)]), step)
        t = move(hand)
    if not went:
        emit(gun, "well", "edge", "FAIL", "the magazine never went in: last well hand_cm %s of r_cm %s; walk %s" % (prev[0] if prev else "-", prev[1] if prev else "-", " ".join(trail[-8:])))
    elif prev is None:
        emit(gun, "well", "edge", "FAIL", "the magazine went in before the first reading: it was never clear of the well (state %s)" % s.get("mag"))
    else:
        h, rc, d = prev
        ok = rc - EDGE_TOL_CM <= h <= rc + EDGE_TOL_CM
        emit(gun, "well", "edge", "PASS" if ok else "FAIL", "the last reading before it went in: well hand_cm %.1f, r_cm %.1f (the magazine %.1f cm from the well's middle by mag_w); walk %s" % (h, rc, d, " ".join(trail[-8:])))
    ok, s = wait_for(lambda s: magst(s) == 0, 3.0)
    said = log.since("reload: ", "leftgrip: the left hand let go")
    R.pup("set", "lg=0")
    emit(gun, row, "function", "PASS" if ok else "FAIL", "B: released (1); out (2) after %.0f cm down; end state %s (want 0); log: %s" % (out_at, s.get("mag"), " | ".join(l for l in said if "magazine" in l)[-380:] or "nothing"))
    emit(gun, "well", "function", "PASS" if ok else "FAIL", "the magazine went in and is seated: state %s" % s.get("mag"))

def make_due(m, pouch):
    """a rack due: the magazine dropped (B, nobody under it), the chambered round fired, a fresh one from the pouch into the well"""
    s = evp.state()
    if rack(s).get("due"): return True, "it was due already"
    if not zone_of(s, "well"): return False, "no well zone"
    if magst(s) == 0:
        R.pup("tap", "b", "0.12")
        ok, s = wait_for(lambda s: magst(s) == 4, 4.0)
        if not ok: return False, "B with nobody under it: the magazine did not drop (state %s)" % s.get("mag")
    R.pup("tap", "rt", "0.15")
    wait_for(lambda s: False, 0.8)                         # the shot (or the dry pull) runs out; nothing to read for a pistol's rounds
    for tries in range(2):
        t = move(pouch, 0.8)
        R.pup("set", "lg=0"); wait_for(lambda s: False, 0.2); R.pup("set", "lg=1")
        ok, s = wait_for(lambda s: magst(s) == 2, 2.5)
        if ok: break
        if tries == 0: B.tell("rounds:30"); wait_for(lambda s: False, 0.6)       # nothing carried: the test's own rounds
    if not ok: R.pup("set", "lg=0"); return False, "LG at the pouch (room %.2f %.2f %.2f): no fresh magazine (state %s)" % (pouch[0], pouch[1], pouch[2], s.get("mag"))
    w = zone_of(s, "well")
    hand = evp.to_room(m, w["w"]); t = move(hand, 0.9)
    for _ in range(18):
        s, _, _ = both(t, 1)
        if magst(s) != 2: break
        hand = steer_mag(m, hand, s); t = move(hand, 0.4)
    ok, s = wait_for(lambda s: magst(s) == 0, 3.0)
    R.pup("set", "lg=0")
    wait_for(lambda s: rack(s).get("due"), 1.5)
    s = evp.state()
    return bool(rack(s).get("due")), "magazine state %s, rack %s" % (s.get("mag"), rack(s))

def shells_ready():
    """a pump gun given empty is filled by the game's own reload on a dry pull (pumpround.py's way)"""
    s = evp.state()
    if ((s.get("shells") or {}).get("loaded") or 0) > 0: return
    if ((s.get("shells") or {}).get("carried") or 0) <= 0: B.tell("rounds:12"); wait_for(lambda s: ((s.get("shells") or {}).get("carried") or 0) > 0, 2.0)
    R.pup("tap", "rt", "0.3")
    last = [-1, 0.0]
    def settled(s):
        n = (s.get("shells") or {}).get("loaded") or 0
        if n != last[0]: last[0], last[1] = n, time.time()
        return n > 0 and time.time() - last[1] > 1.5
    wait_for(settled, 20.0)

def shell_function(gun, m, pouch, port_cm):
    s = evp.state(); sh = s.get("shells") or {}
    l0, c0, in0 = sh.get("loaded"), sh.get("carried"), sh.get("in")
    log = Log()
    t = move(pouch, 0.8)
    R.pup("set", "lg=0"); wait_for(lambda s: False, 0.2); R.pup("set", "lg=1")
    ok, s = wait_for(lambda s: (s.get("shells") or {}).get("st") == 1, 2.5)
    if not ok:
        why = log.since("shells: LG at the pouch")
        emit(gun, "port", "function", "SKIP" if why else "FAIL", "LG at the pouch: no shell in the hand (st %s, loaded %s, carried %s); %s" % ((s.get("shells") or {}).get("st"), l0, c0, why[-1] if why else "the mod said nothing"))
        R.pup("set", "lg=0"); return
    hand, prev, trail = left_cmd(), None, []
    for _ in range(70):
        s, _, _ = both(t, 1)
        sh = s.get("shells") or {}
        if sh.get("st") != 1: break
        prev = sh.get("port_d", -1.0)
        trail.append("%.1f" % (prev * 100.0))
        sr, pr = evp.to_room(m, sh["shell_w"][:3]), evp.to_room(m, sh["port_w"])
        gap = evp.dist(sh["shell_w"][:3], sh["port_w"])
        step = min(gap, STEP_M if prev < PORT_SLOW_M else 0.04)
        hand = plus(hand, unit([pr[k] - sr[k] for k in range(3)]), step)
        t = move(hand)
    ok, s = wait_for(lambda s: ((s.get("shells") or {}).get("in") or 0) > (in0 or 0), 3.0)
    R.pup("set", "lg=0")
    sh = s.get("shells") or {}
    said = log.since("shells: ")
    edge_ok = prev is not None and port_cm - EDGE_TOL_CM <= prev * 100.0 <= port_cm + EDGE_TOL_CM
    emit(gun, "port", "edge", "PASS" if edge_ok else "FAIL", "the last port_d before it slid in: %s cm, the port's reach %.1f cm; walk %s" % ("%.1f" % (prev * 100.0) if prev is not None else "-", port_cm, " ".join(trail[-8:])))
    good = ok and sh.get("loaded") == (l0 or 0) + 1 and sh.get("carried") == (c0 or 0) - 1
    emit(gun, "port", "function", "PASS" if good else "FAIL", "loaded %s -> %s (want +1), carried %s -> %s (want -1), in %s -> %s; log: %s" % (l0, sh.get("loaded"), c0, sh.get("carried"), in0, sh.get("in"), " | ".join(said[-2:]) or "nothing"))

def breech_lines(gun, kind, m):
    B.results.clear()
    B.tell("rounds:12"); wait_for(lambda s: ((s.get("breech") or {}).get("carried") or 0) > 0, 2.0)
    try: {"handcannon": B.handcannon, "gm79": B.gm79, "wolfsbane": B.wolfsbane}[BREECH[kind]](m)
    except Exception as e: emit(gun, "breech", "function", "FAIL", "breechround stopped: %r" % (e,))
    for name, ok in B.results: emit(gun, "breech", "function", "PASS" if ok else "FAIL", name)
    buttons_up(); R.pup("hold", "village")

def one(name, item, number, kind):
    data = evp.DATA
    pouch, port_cm = pouch_point(data), read_port_cm(data)
    buttons_up()
    if not give(item, number): emit(name, "-", "gun", "FAIL", "not in the hand within %.0f s (gun %s)" % (GUN_S, evp.state().get("gun"))); return
    m = R.hand_map(); R.pup("hold", "village")
    wait_for(lambda s: len(s.get("zones", [])) > 0, 2.0)
    if kind == "pump": shells_ready()
    s, zs, _ = both()
    live = [z["id"] for z in s.get("zones", []) if z.get("fitted", True)]
    print("# %s: rows %s; mag %s, rack %s, shells %s" % (name, live, s.get("mag"), rack(s), (s.get("shells") or {}).get("loaded")), flush=True)
    for e in EXPECTED[kind]:
        if e not in live and not (e == "mag" and "mag-hc" in live): emit(name, e, "edge", "FAIL", "MISSING: the gun should have this row and the game lists %s" % (live or "none"))
    o, how = palm_offset(m, live)
    print("# %s: the hand is steered by %s" % (name, how), flush=True)
    rows = [{"row": r} for r in live]
    for row in order_of(kind, rows):
        if row not in DOCK_NO: continue
        if row in ("part", "slide-left") and kind in ("pistol", "bolt", "long"):
            ok, why = make_due(m, pouch)
            print("# %s %s: a rack made due: %s (%s)" % (name, row, ok, why), flush=True)
            R.pup("hold", "village")
        at, start = edge(name, row, m, o)
        if at is None:
            for st in ("dock", "function", "letgo"): emit(name, row, st, "SKIP", "the zone did not wake on the walk in")
            if start is not None: move(start, 0.3)
            continue
        if not dock(name, row):
            emit(name, row, "function", "SKIP", "the hand did not dock"); letgo(name, row, start); continue
        if row in ("mag", "mag-hc"):
            letgo(name, row, start)
            t = move(at, 0.4); both(t)
            mag_function(name, row, m, at)
            move(start, 0.4)
        else:
            if row in ("part", "slide-left") and kind in ("pistol", "bolt", "long"): rack_function(name, row, m, at, kind == "bolt")
            elif row == "grip" and kind == "pump": pump_function(name, row, m, at)
            elif row == "grip" and kind in ("bolt", "long"): hold_function(name, row, m, at)
            elif row == "part" and kind == "gate": hold_function(name, row, m, at)
            else: emit(name, row, "function", "SKIP", "nothing of its own here: see the 'breech' lines")
            letgo(name, row, start)
    if "well" in live and kind in BREECH: emit(name, "well", "edge", "SKIP", "no hand walk here: the round (GM 79) or the right hand (Wolfsbane) is what it measures; breechround's own checks below work it")
    if kind == "pump": shell_function(name, m, pouch, port_cm)
    if kind in BREECH: breech_lines(name, kind, m)
    buttons_up(); R.pup("hold", "village")

def table():
    stages = ["edge", "dock", "function", "letgo"]
    cells = {}
    for gun, row, stage, verdict in LINES:
        k = (gun, row)
        cells.setdefault(k, {})
        rank = {"SKIP": 0, "PASS": 1, "FAIL": 2}
        old = cells[k].get(stage)
        cells[k][stage] = verdict if old is None or rank.get(verdict, 0) > rank.get(old, 0) else old      # several lines in one cell: the worst
    print("\n%-11s %-11s %-6s %-6s %-9s %-6s" % ("gun", "row", "edge", "dock", "function", "letgo"))
    for (gun, row), c in cells.items():
        print("%-11s %-11s %-6s %-6s %-9s %-6s" % (gun, row, c.get("edge", "-"), c.get("dock", "-"), c.get("function", "-"), c.get("letgo", "-")))
    n = {v: sum(1 for l in LINES if l[3] == v) for v in ("PASS", "FAIL", "SKIP")}
    print("%d lines: %d PASS, %d FAIL, %d SKIP" % (len(LINES), n["PASS"], n["FAIL"], n["SKIP"]))
    return n["FAIL"] == 0

if __name__ == "__main__":
    args = sys.argv[1:]
    if "--out" in args:
        i = args.index("--out"); OUT_FILE = args[i + 1]; del args[i:i + 2]
    is_dry = "--dry" in args
    args = [a for a in args if a != "--dry"]
    names = [a.lower() for a in args if a.lower() != "all"]
    if not args: sys.exit(__doc__)
    if is_dry:
        try:
            import evp as _e; data = _e.DATA
        except Exception: data = DATA_FALLBACK
        dry(names, data); sys.exit(0)
    unknown = [n for n in names if n not in [g[0].lower() for g in GUNS]]
    if unknown: sys.exit("no such gun: %s (the names: %s)" % (", ".join(unknown), ", ".join(g[0] for g in GUNS)))
    load_helpers()
    import atexit
    atexit.register(M.put_learned_back, M.keep_learned())      # the robot's own first grips are not left in Tefa's files (F-507)
    atexit.register(buttons_up)
    todo = [g for g in GUNS if not names or g[0].lower() in names]
    for i, g in enumerate(todo):
        if i: print("# REMINDER: Ethan's health cannot be read from the state file: look at it (the live connector) before the next gun", flush=True)
        try: one(*g)
        except Exception as e:
            emit(g[0], "-", "run", "FAIL", "the script itself stopped on this gun: %r" % (e,))
            buttons_up()
    good = table()
    R.pup("hold", "village")
    print("PASS" if good else "FAIL")
    sys.exit(0 if good else 1)
