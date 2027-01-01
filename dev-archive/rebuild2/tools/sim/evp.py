"""evp.py -- the test bench for Enhanced VR Presence, step 1 (2026-12-05, RE8-107): says to the mod what the desktop app
would say (evp.json: puppet mode, the fly switch, a move's step), flies the OpenXR Simulator's head, and reads the mod's
answer (evp_state.json). Used with puppet.py's robot hands (tools/sim/puppet.py run) and robot_boot.sh.

    python evp.py run                       the keeper: rewrites evp.json from evp_cmd.json every 0.4 s ("stop" ends it;
                                            the mod lets go by itself 2 s after the last rewrite)
    python evp.py set key=value ...         puppet=0/1 fly=0/1 lg=0/1 move=mag-insert zone=mag step=12 cmd=take|letgo
                                            pose=x,y,z,qx,qy,qz,qw (the hand's target in the gun's space)  pose=  (none)
    python evp.py state [key ...]           the mod's state file (all of it, or the named keys)
    python evp.py head x,y,z[,yaw,pitch]    put the simulator's head there (room metres, degrees)
    python evp.py still [n]                 n readings (default 12) of both hands, the gun and the body: how much each
                                            moves with nothing changing (the noise floor)
    python evp.py map                       works out where the room sits in the game world (two head places), prints it
    python evp.py circle [cm] [stops]       flies the head round the LEFT hand at cm (default 20), stops (default 12) times,
                                            and prints how far the hands, the gun and the body moved at each stop
    python evp.py home                      the head back where `map` found it
    python evp.py stop
It never brings the game's window forward and never touches the real mouse or keyboard.
"""
import json, math, os, sys, time
sys.path.insert(0, os.path.expanduser("~/github-backups/_lanes-next-wt/plugins/lanes/tools/vrbench"))
import vb_sim

HERE = os.path.dirname(os.path.abspath(__file__))
CMD = os.path.join(HERE, "evp_cmd.json")
MAP = os.path.join(HERE, "evp_map.json")
DATA = r"C:\Steam\steamapps\common\Resident Evil Village BIOHAZARD VILLAGE\reframework\data\visceral_re8"
SAID, STATE = os.path.join(DATA, "evp.json"), os.path.join(DATA, "evp_state.json")
DEFAULT = {"puppet": 0, "fly": 0, "lg": 0, "move": "", "zone": "", "step": 0, "cmd": "", "cmd_seq": 0, "stop": 0}
HOME_HEAD = [0.0, 1.6, 0.0, 0.0, 0.0]          # used until `map` has run

def load(path=CMD, dflt=DEFAULT):
    for _ in range(20):
        try:
            d = dict(dflt); d.update(json.load(open(path))); return d
        except FileNotFoundError: return dict(dflt)
        except Exception: time.sleep(0.005)
    return dict(dflt)

def save(d, path=CMD):
    tmp = "%s.new%d" % (path, os.getpid())            # each program its own: with one name for all, `set` took the keeper's file and the keeper died (2026-12-25)
    with open(tmp, "w") as f: json.dump(d, f)
    for _ in range(50):
        try: os.replace(tmp, path); return
        except PermissionError: time.sleep(0.005)

def said(d):
    out = {"puppet": bool(d["puppet"]), "fly": bool(d["fly"]), "lg": bool(d["lg"]), "move": d["move"], "zone": d.get("zone", ""), "step": d["step"],
           "cmd": d["cmd"], "cmd_seq": int(d["cmd_seq"])}
    if d.get("pose"): out["pose"] = d["pose"]
    # 2026-12-09 (RE8-110, fireclip.h): FIRE: fire=1 arms, fire_seq=n (a new n arms again), fire_frame=f the frame held
    if "fire" in d: out["fire"] = bool(d["fire"])
    if "fire_seq" in d: out["fire_seq"] = int(d["fire_seq"])
    if "fire_frame" in d: out["fire_frame"] = float(d["fire_frame"])
    return out

def state():
    for _ in range(40):
        try: return json.load(open(STATE))
        except Exception: time.sleep(0.03)
    return {}

def fresh_state(wait=0.6):
    time.sleep(wait)                                 # the mod writes it four times a second
    return state()

def head(p):
    p = list(p) + [0.0] * (5 - len(p))
    vb_sim.head(p[0], p[1], p[2], p[3], p[4])
    m = load(MAP, {}); m["head"] = p; save(m, MAP)

def dist(a, b): return math.sqrt(sum((a[i] - b[i]) ** 2 for i in range(3)))

KEYS = ("lhand_w", "rhand_w", "gun_w", "mag_w", "body_w", "lshoulder_w", "neck_w")

def spread(samples):
    """for each key: the furthest any reading is from the first, cm"""
    out = {}
    for k in KEYS:
        first = samples[0].get(k)
        out[k] = None if not first else max(dist(s[k], first) * 100.0 for s in samples if s.get(k))
    return out

def room_map():
    """the room in the game world: world = origin + turn(yaw) * room, from two head places (level)"""
    m = load(MAP, {})
    a_room = m.get("head", HOME_HEAD)
    head(a_room); a = fresh_state(1.0)["cam_w"]
    b_room = list(a_room); b_room[0] += 0.30
    head(b_room); b = fresh_state(1.0)["cam_w"]
    head(a_room); time.sleep(0.6)
    yaw = math.atan2(b[2] - a[2], b[0] - a[0]) - math.atan2(b_room[2] - a_room[2], b_room[0] - a_room[0])
    c, s = math.cos(yaw), math.sin(yaw)
    ox = a[0] - (c * a_room[0] - s * a_room[2]); oz = a[2] - (s * a_room[0] + c * a_room[2]); oy = a[1] - a_room[1]
    went = dist(a, b)
    # 2027-01-01 (shapeproof.py: the robot's hand went half a metre wrong): in some runs the camera does not follow the pretend head
    # at all, and a turn worked out from a move that did not happen is noise. Say so; rackround.hand_map() measures with the hand.
    if not 0.2 < went < 0.4: print("   WARNING: the camera went %.3f m for a 0.30 m move of the head: do NOT trust this map (use rackround.hand_map())" % went)
    m.update({"yaw": yaw, "origin": [ox, oy, oz], "head": a_room, "home": a_room, "went_m": went})
    save(m, MAP)
    return m

def to_room(m, w):
    c, s = math.cos(-m["yaw"]), math.sin(-m["yaw"])
    x, z = w[0] - m["origin"][0], w[2] - m["origin"][2]
    return [c * x - s * z, w[1] - m["origin"][1], s * x + c * z]

if __name__ == "__main__":
    act = sys.argv[1] if len(sys.argv) > 1 else "state"
    if act == "run":
        d = load(); d["stop"] = 0; save(d)
        while True:
            d = load()
            if d.get("stop"): break
            save(said(d), SAID)
            time.sleep(0.4)
        print("evp keeper stopped (the mod lets go within 2 s)")
    elif act == "set":
        d = load()
        for kv in sys.argv[2:]:
            k, v = kv.split("=", 1)
            if k == "pose": d[k] = [float(x) for x in v.split(",")] if v else None
            elif k in ("move", "zone"): d[k] = v
            elif k == "cmd": d[k] = v; d["cmd_seq"] = int(d["cmd_seq"]) + 1
            else: d[k] = float(v)
        save(d); save(said(d), SAID); print(said(d))
    elif act == "state":
        s = fresh_state()
        keys = sys.argv[2:]
        print(json.dumps({k: s.get(k) for k in keys} if keys else s))
    elif act == "head":
        head([float(x) for x in sys.argv[2].split(",")]); print("head at", sys.argv[2])
    elif act == "still":
        n = int(sys.argv[2]) if len(sys.argv) > 2 else 12
        print("still, %d readings, furthest from the first, cm:" % n, {k: (None if v is None else round(v, 2)) for k, v in spread([fresh_state(0.3) for _ in range(n)]).items()})
    elif act == "map":
        m = room_map()
        print("the room's origin in the world %s, turned %.1f deg; the head went %.1f cm in the world for 30 cm in the room" % (
            [round(v, 3) for v in m["origin"]], math.degrees(m["yaw"]), m["went_m"] * 100.0))
    elif act == "home":
        m = load(MAP, {}); head(m.get("home", HOME_HEAD)); print("head home")
    elif act == "circle":
        cm = float(sys.argv[2]) if len(sys.argv) > 2 else 20.0
        stops = int(sys.argv[3]) if len(sys.argv) > 3 else 12
        m = load(MAP, {})
        if "yaw" not in m: m = room_map()
        first = fresh_state()
        centre = to_room(m, first["lhand_w"])
        worst = {k: 0.0 for k in KEYS}
        for i in range(stops):
            a = 2.0 * math.pi * i / stops
            p = [centre[0] + cm * 0.01 * math.sin(a), centre[1], centre[2] + cm * 0.01 * math.cos(a)]
            yaw = math.degrees(a)                      # the simulator's yaw: 0 looks down -Z, positive turns left
            head(p + [yaw, 0.0])
            s = fresh_state(0.9)
            moved = {k: dist(s[k], first[k]) * 100.0 for k in KEYS if s.get(k) and first.get(k)}
            for k, v in moved.items(): worst[k] = max(worst[k], v)
            cam_to_hand = dist(s["cam_w"], s["lhand_w"]) * 100.0
            print("stop %2d  camera %.1f cm from the hand  moved cm: %s" % (i + 1, cam_to_hand, {k: round(v, 2) for k, v in moved.items()}))
        print("WORST over the circle, cm:", {k: round(v, 2) for k, v in worst.items()})
    elif act == "stop":
        d = load(); d["stop"] = 1; save(d)
