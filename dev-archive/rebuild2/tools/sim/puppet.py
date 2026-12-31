"""puppet.py -- rebuild 2's robot hands for the OpenXR Simulator + VR Bench (2026-12-02).

One process keeps BOTH pretend controllers alive (rewritten every 10 ms with a 2 mm wobble, so the mod's sleeping-hand
rule never fires) from one small command file beside it, puppet_cmd.json; every test step only rewrites that file:

    python puppet.py run                 the keeper (start it once, in the background; "stop" ends it)
    python puppet.py set key=value ...   change the command: right=x,y,z,yaw,pitch left=x,y,z,yaw,pitch (room metres,
                                         degrees), lg rg lt rt (0..1), a b x y menu lclick rclick (0/1), lstick=x,y rstick=x,y,
                                         wobble=metres (default 0.002; 0 = the hands perfectly still, for work at the monitor),
                                         follow=0/1 (default 1: the hands walk and turn with the simulator's head)
    python puppet.py hold [game]         THE gun hold, the same for every game (village, the-darkness, ...): the gun
                                         low and close in front, the left hand by the side (HOLD_* below)
    python puppet.py tap <button> [s]    press a button for s seconds (default 0.25), the poses kept
    python puppet.py glide left|right x,y,z [seconds]   move a hand there smoothly (a real hand never teleports)
    python puppet.py show                print the command
    python puppet.py stop
It never brings the game's window forward and never touches the real mouse or keyboard.
"""
import json, math, os, sys, time
sys.path.insert(0, os.path.expanduser("~/github-backups/_lanes-next-wt/plugins/lanes/tools/vrbench"))
import vb_input as I, vb_settings as S

HERE = os.path.dirname(os.path.abspath(__file__))
# 2026-12-06 (Enhanced VR Presence on The Darkness): PUPPET_CMD and PUPPET_EVP point it at another game's files (the
# command file and the app's evp.json); unset = Village's, as before.
CMD = os.environ.get("PUPPET_CMD") or os.path.join(HERE, "puppet_cmd.json")
DEFAULT = {"right": [0.20, 1.40, -0.40, 0, 0], "left": [-0.20, 1.20, -0.30, 0, 0], "lg": 0, "rg": 0, "lt": 0, "rt": 0,
           "a": 0, "b": 0, "x": 0, "y": 0, "menu": 0, "lstick": [0, 0], "rstick": [0, 0], "stop": 0}

# 2026-12-11 (Tefa: "have the darkness robot also hold guns like re8 does, closer to player ... make this sort of gun
# holding universal across all games"): ONE hold for every game's robot. The PLACE is the same everywhere (Village's: the
# gun low and close in front, a little right of the nose; the left hand down by the side); only the WRIST differs, because
# each game lays its gun into the controller its own way. A new game gets its own wrist row, found once by looking at a
# picture (the barrel points straight ahead); until then it takes the "other" row.
HOLD_PLACE_R = [0.08, 1.42, -0.27]     # room metres: right, height, forward (minus = in front)
HOLD_PLACE_L = [-0.45, 1.00, 0.10]     # the left hand hangs by the side
HOLD_WRIST = {                          # yaw, pitch (degrees) that make the game's gun point straight ahead
    "village": [21, 69],                # Visceral RE8 (the LEMI), the hold used since 2026-12-06
    "the-darkness": [0, 55],            # The Darkness port, b086 (the 1911), seen 2026-12-11
    "other": [0, 0],
}

def hold_for(game):
    w = HOLD_WRIST.get(game, HOLD_WRIST["other"])
    return {"right": HOLD_PLACE_R + w, "left": HOLD_PLACE_L + [0, 0]}

def load():
    for _ in range(20):
        try:
            d = dict(DEFAULT); d.update(json.load(open(CMD))); return d
        except FileNotFoundError: return dict(DEFAULT)
        except Exception: time.sleep(0.005)
    return dict(DEFAULT)
def save(d):
    tmp = CMD + ".new"
    json.dump(d, open(tmp, "w"))
    for _ in range(50):
        try: os.replace(tmp, CMD); return
        except PermissionError: time.sleep(0.005)

# 2026-12-06 (Tefa: "when i move around in the game, like walk around and just look around with mouse, the robot right hand
# goes as far forward as it can again"): his keys and mouse in the simulator's window move the SIMULATOR'S HEAD, the body
# follows the head, and hands kept still in the room were left behind (measured: the head 2.7 m from where it started, the
# arms stretched to reach). So "right" / "left" are where the hands are against a head standing at the room's middle
# (0, 1.7, 0, looking ahead), and they walk and turn with the head as a player's would. Not while the app's fly camera is on
# (that flies the same head; the hands must stay put): then they keep where they were when it started. "follow": 0 = the
# old way, fixed in the room.
HEAD_FILE = os.path.join(os.environ.get("LOCALAPPDATA", ""), "OpenXR-Simulator", "runtime_status.json")
EVP_SAID = os.environ.get("PUPPET_EVP") or r"C:\Steam\steamapps\common\Resident Evil Village BIOHAZARD VILLAGE\reframework\data\visceral_re8\evp.json"
_head = {"at": 0.0, "pose": (0.0, 1.7, 0.0, 0.0), "fly": False, "held": None}

# 2026-12-24 (Tefa: "anything you can check yourself in the real headset"): PUPPET_HEAD=real = the headset is the REAL one, lying
# on the desk (robot_boot_slot.sh with REAL=1), so the head's place comes from the mod's own state file ("hmd_room": place and turn),
# not from the simulator's. Taken over only when it moved more than 2 cm or 2 degrees: tracking noise must not shake the hands.
REAL = os.environ.get("PUPPET_HEAD") == "real"
STATE_FILE = os.path.join(os.path.dirname(EVP_SAID), "evp_state.json")
def real_head(was):
    x, y, z, qx, qy, qz, qw = json.load(open(STATE_FILE))["hmd_room"]
    yaw = math.degrees(math.atan2(2 * (qw * qy + qx * qz), 1 - 2 * (qx * qx + qy * qy)))
    moved = math.dist((x, y, z), was[:3]) > 0.02 or abs((yaw - was[3] + 180) % 360 - 180) > 2
    return (x, y, z, yaw) if moved else was

def head_now():
    if time.time() - _head["at"] > 0.05:
        _head["at"] = time.time()
        if REAL:
            try: _head["pose"] = real_head(_head["pose"])
            except Exception: pass
        else:
          try:
            h = json.load(open(HEAD_FILE))["head_tracking"]; p = h["position"]
            _head["pose"] = (p["x"], p["y"], p["z"], math.degrees(h.get("yaw", 0.0)))
          except Exception: pass
        try: _head["fly"] = bool(json.load(open(EVP_SAID)).get("fly"))
        except Exception: pass
    if _head["fly"]:
        if _head["held"] is None: _head["held"] = _head["pose"]
        return _head["held"]
    _head["held"] = None
    return _head["pose"]
def follow(hand, head):
    hx, hy, hz, hyaw = head
    a = math.radians(hyaw); c, s = math.cos(a), math.sin(a)
    x, y, z = hand[0], hand[1] - 1.7, hand[2]
    return [hx + c * x + s * z, hy + y, hz - s * x + c * z, hand[3] + hyaw, hand[4]]

# 2026-12-31 (RT-107): ON A BUSY PC A SHORT PRESS FALLS BETWEEN TWO PICTURES. The 3D window had the processor at 85 %, the game drew 26
# pictures a second with holes in between, and a 0.15 s RG was never seen: the check then blamed the mod. The mod counts the presses it
# saw ("seen" in its state file, bbutton.cpp); a tap it did not see is made once more, and said. A press that WAS seen is never repeated.
def seen(button):
    try: s = json.load(open(STATE_FILE)); return s["seen"][button], s["t"]
    except Exception: return None, 0.0
def tap(button, secs):
    for go in (1, 2, 3):
        n0, _ = seen(button)
        d = load(); d[button] = 1; save(d); time.sleep(secs)
        d = load(); d[button] = 0; save(d); t1 = seen(button)[1]
        if n0 is None: break                                       # a library that does not count, another game, or a button it does not count
        end = time.time() + 1.5; n, t = seen(button)
        while n == n0 and t < t1 + 0.3 and time.time() < end: time.sleep(0.03); n, t = seen(button)   # one state file written after the press (4 a second)
        if n != n0: break
        print("the game never saw this press (a busy PC): press %d" % (go + 1), flush=True)
        with open(os.path.join(HERE, "__pycache__", "lost-presses.txt"), "a") as f: f.write("%s %s press %d not seen\n" % (time.strftime("%Y-%m-%d %H:%M:%S"), button, go))
    print("tapped", button)

STUCK_S = 30        # the keeper gives up only after the bench's file could not be written for this long
def write(d, w):
    inp = I.Input().mode(poses="set", buttons="set")
    r, l = d["right"], d["left"]
    if d.get("follow", 1):
        hd = head_now(); r, l = follow(r, hd), follow(l, hd)
    rp = I.pose_from_ypr([r[0] + w, r[1], r[2]], r[3], r[4]); lp = I.pose_from_ypr([l[0] + w, l[1], l[2]], l[3], l[4])
    inp.hand(S.HAND_RIGHT, grip=rp, aim=rp, squeeze=float(d["rg"]), trigger=float(d["rt"]), stick=tuple(d["rstick"]),
             a=bool(d["a"]), b=bool(d["b"]), stick_click=bool(d.get("rclick", 0)))
    inp.hand(S.HAND_LEFT, grip=lp, aim=lp, squeeze=float(d["lg"]), trigger=float(d["lt"]), stick=tuple(d["lstick"]),
             x=bool(d["x"]), y=bool(d["y"]), menu=bool(d["menu"]), stick_click=bool(d.get("lclick", 0)))   # lclick / rclick: 2026-12-09 (Window View's CONTROL mode)
    I.write(inp)

if __name__ == "__main__":
    act = sys.argv[1] if len(sys.argv) > 1 else "show"
    if act == "run":
        d = load(); d["stop"] = 0; save(d)
        t0 = time.time(); stamp = 0; stuck = 0.0
        while True:
            try: m = os.path.getmtime(CMD)
            except OSError: m = 0
            if m != stamp: stamp = m; d = load()
            if d.get("stop"): break
            # RE8-255 / F-584 (2026-12-24): a game closing can hold the bench's file open for a moment; until then one such
            # moment ended the keeper and the hands stood where they were. Now it goes on trying, and says so.
            try:
                write(d, float(d.get("wobble", 0.002)) * math.sin((time.time() - t0) * 40.0))   # "wobble": metres; 0 = still (Tefa 2026-12-06: "i need them to be still")
                if stuck: print("puppet: the bench's file is free again after %.1f s" % (time.time() - stuck), flush=True); stuck = 0.0
            except OSError as e:
                if not stuck: stuck = time.time(); print("puppet: %s: trying on for %d s" % (e, STUCK_S), flush=True)
                if time.time() - stuck > STUCK_S: print("puppet: gave up", flush=True); raise
            time.sleep(0.01)
        inp = I.Input().mode(poses="pass", buttons="pass"); I.write(inp)
        print("puppet stopped")
    elif act == "set":
        d = load()
        for kv in sys.argv[2:]:
            k, v = kv.split("=", 1)
            d[k] = [float(x) for x in v.split(",")] if "," in v else float(v)
        save(d); print({k: d[k] for k in ("right", "left", "lg", "rg", "lt", "rt", "b")})
    elif act == "hold":
        game = sys.argv[2] if len(sys.argv) > 2 else "village"
        d = load(); d.update(hold_for(game)); save(d)
        print("the gun hold for", game if game in HOLD_WRIST else game + " (no wrist row yet: 'other')", d["right"], d["left"])
    elif act == "tap":
        tap(sys.argv[2], float(sys.argv[3]) if len(sys.argv) > 3 else 0.25)
    elif act == "glide":
        hand = sys.argv[2]; to = [float(x) for x in sys.argv[3].split(",")]; secs = float(sys.argv[4]) if len(sys.argv) > 4 else 0.6
        d = load(); frm = list(d[hand]); n = max(2, int(secs / 0.02))
        for i in range(1, n + 1):
            k = i / n; k = k * k * (3 - 2 * k)
            d = load(); d[hand] = [frm[j] + (to[j] - frm[j]) * k for j in range(len(to))] + frm[len(to):]; save(d); time.sleep(0.02)
        print(hand, "at", [round(v, 3) for v in d[hand]])
    elif act == "stop":
        d = load(); d["stop"] = 1; save(d)
    else:
        print(load())
