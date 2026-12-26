"""worldround.py -- 2026-12-26 (the EVP test job, step 5): DO THE HANDS AND THE HELD GUN STOP ON THE GAME'S OWN WORLD? Measured, not
believed: the game is asked where its solid surfaces are (the probe console, the engine's own ray test on the "world" recipe of
modding-notes/2026-12-16d: layer 2, every mask bit but the first), the robot pushes a hand or the gun's muzzle through one, and the
DRAWN hand is read at every centimetre.

    python worldround.py where                         where Ethan stands (world place, the scene, what is under his feet)
    python worldround.py scan                          26 ways out from the head and each hand, to 1.2 m: a table, and up to four
                                                       surfaces the robot can reach (kept for `push`)
    python worldround.py push <n> left|right|gun       surface n of the last scan: from 15 cm outside to 15 cm inside in 1 cm steps
    python worldround.py all [--out file]              scan, then every picked surface with left, right and gun, with collide.on 1
                                                       and 0 (and with the body / world spheres taken out, if the file has any);
                                                       wall.txt and solids.json are put back byte for byte
    python worldround.py move <forward m> [right m]    Ethan put somewhere else on the same floor (the character controller's warp),
                                                       only when a ray finds floor there and no wall on the way. UNPROVEN: read the note
    python worldround.py --dry                         the plan and every number, no game needed
Verdict a push: STOPS = the drawn point never went deeper than STOP_MM into the surface; PASSES THROUGH otherwise.
Needs Village in play on the OpenXR Simulator (robot_boot_slot.sh church-lemi: it puts the probe in), puppet.py run and evp.py run
going, the EVP app closed. Never touches the real mouse or keyboard. NOT RUN when written (the reader may not launch the game).
"""
import json, math, os, sys, time

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)

# ---- the named numbers --------------------------------------------------------------------------------------------------
WORLD_LAYER = 2                 # app.CollisionManager.Layer "Character": with WORLD_MASK only the world's solid shapes answer
WORLD_MASK = "0xFFFFFFFF & ~1"  # every bit but the first (the player's); Lua text
SCAN_M = 1.2                    # how far each of the 26 rays looks
REACH_M = 0.75                  # a surface is picked when its point is this near a shoulder
FLOOR_REACH_M = 1.7             # ... the floor is picked anyway (the arm is a rubber arm; the controller itself goes anywhere)
PICKS = 4
SAME_PLANE_COS = 0.95           # two hits whose normals agree this well ...
SAME_PLANE_M = 0.05             # ... and whose planes are this near are one surface
OUT_M = 0.15                    # a push starts this far outside the surface ...
IN_M = 0.15                     # ... and ends this far inside
STEP_M = 0.01
GLIDE_S = 0.15
FRESH_S = 1.6                   # two fresh writes of evp_state.json are waited for this long at most
RAY_BACK_M = 0.40               # the re-check ray at the drawn point starts this far outside along the normal ...
RAY_ON_M = 0.40                 # ... and ends this far inside
RECHECK_EVERY = 1               # ask the game again at every n-th step (each asking costs about 0.6 s)
STOP_MM = 10.0                  # deeper than this = it went through
FOLLOW_SLOPE = 0.8              # inside the surface the drawn point moves this much per commanded cm or more = it follows one for one
FLOOR_UP = 0.7                  # a normal this much up = a floor or a top
WALL_LEVEL = 0.3                # a normal this little up or down = a wall
TOP_ABOVE_FEET_M = 0.15         # an up-facing surface this far above the feet is a table / sill / rail top, not the floor
MUZZLE_FALLBACK = [0.0, 0.0525, 0.1286]   # the LEMI's muzzle in the gun's own frame, metres (gsfit.py's joint list); used when the probe finds no muzzle joint
MOVE_STEP_UP_M = 0.25           # `move`: the floor at the new place may be this much higher or lower
PROBE_WAIT_S = 6.0
SETTLE_S = 1.2                  # after a settings file is changed: the mod reads it twice in this time
SCAN_FILE = os.path.join(HERE, "__pycache__", "worldround_scan.json")
DIRS = [(x, y, z) for x in (-1, 0, 1) for y in (-1, 0, 1) for z in (-1, 0, 1) if (x, y, z) != (0, 0, 0)]   # right, up, ahead of the view
DIR_WORD = {-1: ("left", "down", "back"), 0: ("", "", ""), 1: ("right", "up", "ahead")}

evp = R = probe = None
OUT_FILE = None

def load_helpers():
    global evp, R, probe
    import evp as _e, rackround as _r, probe as _p
    evp, R, probe = _e, _r, _p

def say(line):
    print(line, flush=True)
    if OUT_FILE:
        with open(OUT_FILE, "a", encoding="utf-8") as f: f.write(line + "\n")

def dir_name(d): return "-".join(w for w in (DIR_WORD[d[2]][2], DIR_WORD[d[0]][0], DIR_WORD[d[1]][1]) if w)
def dot(a, b): return sum(a[i] * b[i] for i in range(3))
def sub(a, b): return [a[i] - b[i] for i in range(3)]
def add(a, b, k=1.0): return [a[i] + b[i] * k for i in range(3)]
def norm(a):
    n = math.sqrt(dot(a, a)) or 1.0
    return [x / n for x in a]

# ---- the game asked through the probe (probe.py run: Lua text in, text out) ------------------------------------------------
LUA_HEAD = """
local sys = sdk.get_native_singleton("via.physics.System")
local m_ray = sdk.find_type_definition("via.physics.System"):get_method("castRay(via.physics.CastRayQuery, via.physics.CastRayResult)")
local q = sdk.create_instance("via.physics.CastRayQuery"):add_ref(); local r = sdk.create_instance("via.physics.CastRayResult"):add_ref()
local function ray(ax, ay, az, bx, by, bz)
  q:call("setRay(via.vec3, via.vec3)", Vector3f.new(ax, ay, az), Vector3f.new(bx, by, bz)); q:call("clearOptions"); q:call("enableAllHits"); q:call("enableNearSort")
  local fi = q:call("get_FilterInfo"); fi:call("set_Group", 0); fi:call("set_MaskBits", %s); fi:call("set_Layer", %d); q:call("set_FilterInfo", fi)
  m_ray:call(sys, q, r)
  local n = r:call("get_NumContactPoints") or 0
  if n == 0 then return "none" end
  local c = r:call("getContactPoint(System.UInt32)", 0)
  local p, nn = c:get_field("Position"), c:get_field("Normal")
  local name = "?"
  pcall(function() name = r:call("getContactCollidable(System.UInt32)", 0):call("get_GameObject"):call("get_Name") end)
  return string.format("hit;%%.4f;%%.4f;%%.4f;%%.4f;%%.4f;%%.4f;%%.4f;%%s", p.x, p.y, p.z, nn.x, nn.y, nn.z, c:get_field("Distance") or -1, tostring(name))
end
""" % (WORLD_MASK, WORLD_LAYER)

LUA_RAYS = LUA_HEAD + """
local out = {}
for i, e in ipairs({ @RAYS@ }) do
  local ok, line = pcall(ray, e[1], e[2], e[3], e[4], e[5], e[6])
  out[#out + 1] = tostring(i) .. ";" .. (ok and line or ("error;" .. tostring(line)))
end
return table.concat(out, "\\n")
"""

LUA_WHERE = LUA_HEAD + """
local pl = re8vr and re8vr.player
if not pl then return "noplayer" end
local p = pl:call("get_Transform"):call("get_Position")
local scene = "?"
pcall(function() scene = tostring(P.scene():call("get_Name")) end)
local under = "?"
pcall(function() under = ray(p.x, p.y + 0.5, p.z, p.x, p.y - 2.0, p.z) end)
local mz = "nomuzzle"
pcall(function()
  local go = re8vr.weapon and re8vr.weapon:get_field("<owner>k__BackingField")
  local tf = go and go:call("get_Transform")
  local j = tf and (tf:call("getJointByName", "vfx_muzzle") or tf:call("getJointByName", "vfx_muzzle1"))
  if j then local m = j:call("get_Position"); mz = string.format("muzzle;%.4f;%.4f;%.4f", m.x, m.y, m.z) end
end)
return string.format("where;%.3f;%.3f;%.3f;%s", p.x, p.y, p.z, scene) .. "\\n" .. "under;" .. tostring(under) .. "\\n" .. mz
"""

LUA_MOVE = LUA_HEAD + """
local pl = re8vr and re8vr.player
if not pl then return "noplayer" end
local tf = pl:call("get_Transform")
local p = tf:call("get_Position")
local tx, tz = @TX@, @TZ@
local way = ray(p.x, p.y + 1.0, p.z, tx, p.y + 1.0, tz)
if way ~= "none" then return "blocked;" .. way end
local floor = ray(tx, p.y + 1.0, tz, tx, p.y - 1.0, tz)
if floor == "none" then return "nofloor" end
local fy = tonumber(string.match(floor, "^hit;[^;]+;([^;]+);"))
if not fy or math.abs(fy - p.y) > @STEP@ then return "step;" .. floor end
local cc = pl:call("getComponent(System.Type)", sdk.typeof("via.physics.CharacterController"))
if not cc then return "nocontroller" end
tf:call("set_Position", Vector3f.new(tx, fy, tz))
cc:call("warp")
local a = tf:call("get_Position")
return string.format("moved;%.3f;%.3f;%.3f", a.x, a.y, a.z)
"""

def ask(lua):
    text = probe.run(lua, PROBE_WAIT_S)
    if text.startswith("NO ANSWER"): raise RuntimeError(text)
    lines = text.splitlines()
    return lines[1:] if lines and lines[0].startswith("run ") else lines

def parse_hit(fields):
    """['hit', px, py, pz, nx, ny, nz, dist, name] -> dict, or None"""
    if not fields or fields[0] != "hit" or len(fields) < 9: return None
    v = [float(x) for x in fields[1:8]]
    return {"p": v[0:3], "n": norm(v[3:6]), "dist": v[6], "name": ";".join(fields[8:])}

def rays(pairs):
    """[(a, b)] world points -> a hit dict or None for each, the normal turned to face the ray's start"""
    text = ", ".join("{ %.4f, %.4f, %.4f, %.4f, %.4f, %.4f }" % (a[0], a[1], a[2], b[0], b[1], b[2]) for a, b in pairs)
    out = [None] * len(pairs)
    for line in ask(LUA_RAYS.replace("@RAYS@", text)):
        f = line.split(";")
        try: i = int(f[0]) - 1
        except ValueError: continue
        h = parse_hit(f[1:])
        if h is None or not 0 <= i < len(pairs): continue
        if dot(h["n"], sub(pairs[i][0], h["p"])) < 0: h["n"] = [-x for x in h["n"]]
        h["dist"] = math.sqrt(dot(sub(h["p"], pairs[i][0]), sub(h["p"], pairs[i][0])))     # our own: the engine's "Distance" is not trusted blind
        out[i] = h
    return out

def fresh(after=None, writes=2):
    """evp_state.json as written `writes` times after `after`"""
    after = time.time() if after is None else after
    end, seen, last = time.time() + FRESH_S, 0, 0.0
    while time.time() < end:
        try: t = os.path.getmtime(evp.STATE)
        except OSError: time.sleep(0.03); continue
        if t > after and t != last: last = t; seen += 1
        if seen >= writes: break
        time.sleep(0.03)
    return evp.state()

def where():
    s = fresh()
    info = {"at": None, "scene": "?", "under": "?", "muzzle": None, "feet_y": (s.get("body_w") or [0, 0, 0])[1]}
    for line in ask(LUA_WHERE):
        f = line.split(";")
        if f[0] == "where" and len(f) >= 5: info["at"], info["scene"] = [float(x) for x in f[1:4]], f[4]
        elif f[0] == "under":
            h = parse_hit(f[1:])
            if h: info["under"] = h["name"]; info["feet_y"] = h["p"][1]
        elif f[0] == "muzzle" and len(f) >= 4 and s.get("gun_w"):
            g = s["gun_w"]
            info["muzzle"] = R.qrot([-g[3], -g[4], -g[5], g[6]], [float(f[i + 1]) - g[i] for i in range(3)])
    at = info["at"] or (s.get("body_w") or [0, 0, 0])[:3]
    say("where\tEthan at %.2f %.2f %.2f\tscene %s\tunder his feet: %s\tgun %s (%s)\tsolids in the file: %s" % (
        at[0], at[1], at[2], info["scene"], info["under"], s.get("gunname") or s.get("gun"),
        "muzzle joint %.0f %.0f %.0f mm in the gun's frame" % tuple(x * 1000 for x in info["muzzle"]) if info["muzzle"] else "no muzzle joint found: the LEMI's place is used",
        (s.get("solids") or {}).get("shapes")))
    return info, s

def kind_of(h, feet_y):
    up = h["n"][1]
    name = h["name"].lower()
    if "door" in name: return "door"
    if up >= FLOOR_UP: return "floor" if h["p"][1] < feet_y + TOP_ABOVE_FEET_M else "top (table / sill / rail)"
    if abs(up) <= WALL_LEVEL: return "wall"
    return "underside" if up <= -FLOOR_UP else "slope"

def view_axes(s):
    """right, up, ahead of the view, level (from the game's camera)"""
    c = s.get("cam_w") or [0, 0, 0, 0, 0, 0, 1]
    f = R.qrot(c[3:7], [0, 0, -1]); f = norm([f[0], 0.0, f[2]])
    return [-f[2], 0.0, f[0]], [0.0, 1.0, 0.0], f

def scan(quiet=False):
    info, s = where()
    right, up, ahead = view_axes(s)
    origins = [("head", (s.get("cam_w") or [None])[:3]), ("left hand", (s.get("lhand_w") or [None])[:3]), ("right hand", (s.get("rhand_w") or [None])[:3])]
    origins = [(n, o) for n, o in origins if o and len(o) == 3]
    pairs, labels = [], []
    for name, o in origins:
        for d in DIRS:
            w = norm([right[i] * d[0] + up[i] * d[1] + ahead[i] * d[2] for i in range(3)])
            pairs.append((o, add(o, w, SCAN_M))); labels.append((name, dir_name(d)))
    hits = rays(pairs)
    if not quiet: say("scan\tfrom\tway\tdistance cm\tnormal\tkind\tthe game's object")
    found = []
    for (name, way), h in zip(labels, hits):
        if h is None:
            if not quiet: say("scan\t%s\t%s\t-\t-\tnothing within %.1f m\t-" % (name, way, SCAN_M))
            continue
        h["kind"], h["from"], h["way"] = kind_of(h, info["feet_y"]), name, way
        found.append(h)
        if not quiet: say("scan\t%s\t%s\t%.1f\t%.2f %.2f %.2f\t%s\t%s" % (name, way, h["dist"] * 100, h["n"][0], h["n"][1], h["n"][2], h["kind"], h["name"]))
    ls = (s.get("lshoulder_w") or s.get("neck_w") or s.get("cam_w") or [0, 0, 0])[:3]
    nk = (s.get("neck_w") or ls)[:3]
    rs = add(nk, sub(nk, ls))                                    # the right shoulder: the left one mirrored through the neck
    planes = []
    for h in sorted(found, key=lambda h: h["dist"]):
        reach = min(math.dist(h["p"], ls), math.dist(h["p"], rs))
        if reach > (FLOOR_REACH_M if h["kind"] == "floor" else REACH_M): continue
        if any(dot(h["n"], p["n"]) > SAME_PLANE_COS and abs(dot(sub(h["p"], p["p"]), p["n"])) < SAME_PLANE_M for p in planes): continue
        h["reach"] = reach
        planes.append(h)
    picks = []
    for want in ("wall", "top (table / sill / rail)", "door", "floor"):          # one of each kind first, then whatever is nearest
        p = next((p for p in planes if p["kind"] == want and p not in picks), None)
        if p: picks.append(p)
    for p in planes:
        if len(picks) >= PICKS: break
        if p not in picks: picks.append(p)
    picks = picks[:PICKS]
    for i, p in enumerate(picks):
        say("pick\t%d\t%s\t%s\tat %.2f %.2f %.2f\tnormal %.2f %.2f %.2f\t%.0f cm from the nearer shoulder\tfound from the %s, %s" % (
            i + 1, p["kind"], p["name"], p["p"][0], p["p"][1], p["p"][2], p["n"][0], p["n"][1], p["n"][2], p["reach"] * 100, p["from"], p["way"]))
    if not picks: say("pick\t0\tNOTHING within reach here: walk or move Ethan nearer a wall or a table and scan again")
    os.makedirs(os.path.dirname(SCAN_FILE), exist_ok=True)
    json.dump({"where": info, "picks": picks}, open(SCAN_FILE, "w"))
    return info, picks

def drawn(s, what, muzzle):
    """the world point that is pushed: the drawn wrist, or the gun's muzzle"""
    if what == "left": return (s.get("lhand_w") or [None])[:3]
    if what == "right": return (s.get("rhand_w") or [None])[:3]
    g = s.get("gun_w")
    return add(g[:3], R.qrot(g[3:7], muzzle)) if g else [None]

def push(m, info, surf, what, label=""):
    """the hand or the muzzle through the surface along its inward normal; (deepest mm, slope, the line)"""
    hand = "left" if what == "left" else "right"
    muzzle = info.get("muzzle") or MUZZLE_FALLBACK
    R.pup("hold", "village")
    s = fresh()
    x0 = drawn(s, what, muzzle)
    if what == "gun" and not s.get("gun_w"): say("push\t%s\t%s\tSKIP\tno gun in the hand" % (label, what)); return None
    if not x0 or x0[0] is None: say("push\t%s\t%s\tSKIP\tthe drawn %s cannot be read" % (label, what, what)); return None
    cmd0 = list(json.load(open(os.path.join(HERE, "puppet_cmd.json")))[hand][:3])
    off = sub(evp.to_room(m, x0), cmd0)                       # the pushed point against the robot's command, in the room
    p0, n = surf["p"], surf["n"]
    def cmd_at(depth): return sub(evp.to_room(m, add(p0, n, -depth)), off)
    R.pup("glide", hand, "%.4f,%.4f,%.4f" % tuple(cmd_at(-OUT_M)), "0.9")
    t = time.time()
    rows, deepest_plane, deepest_ray, k = [], -1e9, None, 0
    depth = -OUT_M
    while depth <= IN_M + 1e-6:
        s = fresh(t)
        x = drawn(s, what, muzzle)
        if x and x[0] is not None:
            plane_mm = -dot(sub(x, p0), n) * 1000.0             # + = inside the surface's plane
            ray_mm = None
            if k % RECHECK_EVERY == 0:
                h = rays([(add(x, n, RAY_BACK_M), add(x, n, -RAY_ON_M))])[0]
                if h is not None: ray_mm = (RAY_BACK_M - h["dist"]) * 1000.0
            rows.append((depth * 1000.0, plane_mm, ray_mm))
            deepest_plane = max(deepest_plane, plane_mm)
            if ray_mm is not None: deepest_ray = ray_mm if deepest_ray is None else max(deepest_ray, ray_mm)
        depth += STEP_M; k += 1
        if depth <= IN_M + 1e-6:
            R.pup("glide", hand, "%.4f,%.4f,%.4f" % tuple(cmd_at(depth)), "%.2f" % GLIDE_S)
            t = time.time()
    R.pup("glide", hand, "%.4f,%.4f,%.4f" % tuple(cmd_at(-OUT_M)), "0.6")
    R.pup("hold", "village")
    inside = [(c, p) for c, p, _ in rows if c > 0]
    slope = None
    if len(inside) >= 3:
        mc, mp = sum(c for c, _ in inside) / len(inside), sum(p for _, p in inside) / len(inside)
        den = sum((c - mc) ** 2 for c, _ in inside)
        slope = sum((c - mc) * (p - mp) for c, p in inside) / den if den > 0 else None
    deepest = deepest_ray if deepest_ray is not None else deepest_plane
    verdict = "STOPS" if deepest < STOP_MM else "PASSES THROUGH"
    how = "-" if slope is None else "follows the command one for one" if slope >= FOLLOW_SLOPE else "stays behind the command (%.2f mm a commanded mm)" % slope
    walk = " ".join("%.0f:%.0f%s" % (c, p, "" if r is None else "/%.0f" % r) for c, p, r in rows[::3])
    say("push\t%s\t%s\t%s\tdeepest %.0f mm (by the plane %.0f, by the game's own surface at the drawn point %s)\t%s\t%s\tcommanded:drawn/asked mm: %s" % (
        label, what, surf["kind"], deepest, deepest_plane, "%.0f" % deepest_ray if deepest_ray is not None else "no answer", verdict, how, walk))
    return {"deepest": deepest, "verdict": verdict, "slope": slope}

class Kept:
    """a settings file changed for a pass and put back byte for byte"""
    def __init__(self, name): self.path = os.path.join(evp.DATA, name); self.old = open(self.path, "rb").read() if os.path.exists(self.path) else None
    def write(self, text):
        with open(self.path, "w", encoding="utf-8", newline="\n") as f: f.write(text)
    def back(self):
        if self.old is None:
            if os.path.exists(self.path): os.remove(self.path)
        else: open(self.path, "wb").write(self.old)
        return (open(self.path, "rb").read() if os.path.exists(self.path) else None) == self.old

def set_collide(kept, on):
    """wall.txt's first number (collide.on: the bridge writes this very file; wall.cpp reads it again every 0.5 s)"""
    words = (kept.old or b"1 4.5 4.0 7.0 0").decode("utf-8", "replace").split()
    words[0] = "1" if on else "0"
    kept.write(" ".join(words) + "\n")
    time.sleep(SETTLE_S)                                         # two reads of the file by the mod (0.5 s each); the mod says nothing to poll for when the value did not change

def run_all():
    m = R.hand_map(); R.pup("hold", "village")
    info, picks = scan()
    if not picks: return False
    s = fresh()
    shapes = (s.get("solids") or {}).get("shapes") or 0
    wall, solids = Kept("wall.txt"), Kept("solids.json")
    passes = [("collide.on 1", True, False), ("collide.on 0", False, False)]
    if shapes: passes.append(("collide.on 1, body / world spheres out", True, True))
    else: say("note\tsolids.json holds no body or world sphere: there is nothing of that kind to switch off here")
    table = []
    try:
        for label, on, no_solids in passes:
            set_collide(wall, on)
            if no_solids: solids.write(json.dumps({"show": False, "sel": -1, "node": -1, "spheres": []})); time.sleep(0.6)
            for i, surf in enumerate(picks):
                for what in ("left", "right", "gun"):
                    r = push(m, info, surf, what, "%d %s | %s" % (i + 1, surf["name"], label))
                    table.append((info["scene"], i + 1, surf["kind"], surf["name"], what, label, r))
            if no_solids: solids.back(); time.sleep(0.6)
    finally:
        ok = wall.back() and solids.back()
        say("files\twall.txt and solids.json are back byte for byte: %s" % ok)
        R.pup("hold", "village")
    say("\nplace\tsurface\tkind\tpushed\tswitch\tdeepest mm\tverdict")
    for scene, n, kind, name, what, label, r in table:
        say("%s\t%d %s\t%s\t%s\t%s\t%s\t%s" % (scene, n, name, kind, what, label, "-" if r is None else "%.0f" % r["deepest"], "SKIP" if r is None else r["verdict"]))
    stops = sum(1 for t in table if t[6] and t[6]["verdict"] == "STOPS")
    say("%d pushes: %d STOP, %d PASS THROUGH, %d skipped" % (len(table), stops, sum(1 for t in table if t[6] and t[6]["verdict"] != "STOPS"), sum(1 for t in table if t[6] is None)))
    return True

def move(forward, right_m):
    info, s = where()
    right, up, ahead = view_axes(s)
    at = info["at"] or s["body_w"][:3]
    to = [at[i] + ahead[i] * forward + right[i] * right_m for i in range(3)]
    ans = ask(LUA_MOVE.replace("@TX@", "%.4f" % to[0]).replace("@TZ@", "%.4f" % to[2]).replace("@STEP@", "%.2f" % MOVE_STEP_UP_M))
    say("move\tasked %.2f m ahead, %.2f m right\t%s" % (forward, right_m, " | ".join(ans)))
    time.sleep(0.5)
    where()

def dry():
    print("worldround --dry: the plan (no game is asked)")
    print("the world is asked on layer %d with the mask %s (the 'world' recipe of modding-notes 2026-12-16d): rays, first hit, nearest first" % (WORLD_LAYER, WORLD_MASK))
    print("where: Ethan's place, the scene's name, the object under his feet, the gun's muzzle joint (vfx_muzzle / vfx_muzzle1) in the gun's own frame")
    print("scan:  %d ways (right / up / ahead of the view, level) x 3 starts (head, left hand, right hand) = %d rays of %.1f m, one probe question" % (len(DIRS), 3 * len(DIRS), SCAN_M))
    print("       the ways: " + ", ".join(dir_name(d) for d in DIRS))
    print("       kinds: normal up >= %.1f and under %.0f cm above the feet = floor, higher = top (table / sill / rail); |up| <= %.1f = wall; 'door' in the object's name = door" % (FLOOR_UP, TOP_ABOVE_FEET_M * 100, WALL_LEVEL))
    print("       picks: up to %d, within %.0f cm of a shoulder (the floor within %.0f cm), one plane once (normals agree %.2f, %.0f cm), a wall, a top, a door and the floor first" % (PICKS, REACH_M * 100, FLOOR_REACH_M * 100, SAME_PLANE_COS, SAME_PLANE_M * 100))
    n = int(round((OUT_M + IN_M) / STEP_M)) + 1
    print("push:  %d steps of %.0f mm from %.0f cm outside to %.0f cm inside, along the surface's inward normal; at each: evp_state lhand_w / rhand_w / gun_w + muzzle," % (n, STEP_M * 1000, OUT_M * 100, IN_M * 100))
    print("       depth by the scan's plane, and by a fresh ray at the drawn point every %d step(s) (%.0f cm outside to %.0f cm inside)" % (RECHECK_EVERY, RAY_BACK_M * 100, RAY_ON_M * 100))
    print("       STOPS = never deeper than %.0f mm; 'follows one for one' = inside, %.1f mm or more drawn per commanded mm" % (STOP_MM, FOLLOW_SLOPE))
    print("all:   scan, then every pick x (left, right, gun) x (collide.on 1, collide.on 0, and spheres out when solids.json has any):")
    print("       at most %d x 3 x 3 = %d pushes of about %d s each; wall.txt and solids.json put back byte for byte" % (PICKS, PICKS * 9, int(n * (0.6 * (1.0 / RECHECK_EVERY) + 0.75))))
    print("move:  the character controller's warp to a place ahead / right, only with floor found there within %.0f cm of this floor's height and no world hit on the way (UNPROVEN)" % (MOVE_STEP_UP_M * 100))
    print("kept:  the last scan in __pycache__/worldround_scan.json (for `push <n>`)")

if __name__ == "__main__":
    args = sys.argv[1:]
    if "--out" in args:
        i = args.index("--out"); OUT_FILE = args[i + 1]; del args[i:i + 2]
    if not args: sys.exit(__doc__)
    if "--dry" in args: dry(); sys.exit(0)
    load_helpers()
    import atexit
    atexit.register(lambda: R.pup("set", "lg=0", "lt=0", "rg=0", "rt=0"))
    act = args[0]
    if act == "where": where()
    elif act == "scan": scan()
    elif act == "push" and len(args) >= 3 and args[2] in ("left", "right", "gun"):
        kept = json.load(open(SCAN_FILE))
        n = int(args[1])
        if not 1 <= n <= len(kept["picks"]): sys.exit("no surface %d in the last scan (it has %d)" % (n, len(kept["picks"])))
        m = R.hand_map(); R.pup("hold", "village")
        info, _ = where()
        push(m, info, kept["picks"][n - 1], args[2], "%d %s" % (n, kept["picks"][n - 1]["name"]))
    elif act == "all": sys.exit(0 if run_all() else 1)
    elif act == "move" and len(args) >= 2: move(float(args[1]), float(args[2]) if len(args) > 2 else 0.0)
    else: sys.exit(__doc__)
