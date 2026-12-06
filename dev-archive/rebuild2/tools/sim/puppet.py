"""puppet.py -- rebuild 2's robot hands for the OpenXR Simulator + VR Bench (2026-12-02).

One process keeps BOTH pretend controllers alive (rewritten every 10 ms with a 2 mm wobble, so the mod's sleeping-hand
rule never fires) from one small command file beside it, puppet_cmd.json; every test step only rewrites that file:

    python puppet.py run                 the keeper (start it once, in the background; "stop" ends it)
    python puppet.py set key=value ...   change the command: right=x,y,z,yaw,pitch left=x,y,z,yaw,pitch (room metres,
                                         degrees), lg rg lt rt (0..1), a b x y menu (0/1), lstick=x,y rstick=x,y,
                                         wobble=metres (default 0.002; 0 = the hands perfectly still, for work at the monitor)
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
CMD = os.path.join(HERE, "puppet_cmd.json")
DEFAULT = {"right": [0.20, 1.40, -0.40, 0, 0], "left": [-0.20, 1.20, -0.30, 0, 0], "lg": 0, "rg": 0, "lt": 0, "rt": 0,
           "a": 0, "b": 0, "x": 0, "y": 0, "menu": 0, "lstick": [0, 0], "rstick": [0, 0], "stop": 0}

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

def write(d, w):
    inp = I.Input().mode(poses="set", buttons="set")
    r, l = d["right"], d["left"]
    rp = I.pose_from_ypr([r[0] + w, r[1], r[2]], r[3], r[4]); lp = I.pose_from_ypr([l[0] + w, l[1], l[2]], l[3], l[4])
    inp.hand(S.HAND_RIGHT, grip=rp, aim=rp, squeeze=float(d["rg"]), trigger=float(d["rt"]), stick=tuple(d["rstick"]),
             a=bool(d["a"]), b=bool(d["b"]))
    inp.hand(S.HAND_LEFT, grip=lp, aim=lp, squeeze=float(d["lg"]), trigger=float(d["lt"]), stick=tuple(d["lstick"]),
             x=bool(d["x"]), y=bool(d["y"]), menu=bool(d["menu"]))
    I.write(inp)

if __name__ == "__main__":
    act = sys.argv[1] if len(sys.argv) > 1 else "show"
    if act == "run":
        d = load(); d["stop"] = 0; save(d)
        t0 = time.time(); stamp = 0
        while True:
            try: m = os.path.getmtime(CMD)
            except OSError: m = 0
            if m != stamp: stamp = m; d = load()
            if d.get("stop"): break
            write(d, float(d.get("wobble", 0.002)) * math.sin((time.time() - t0) * 40.0))   # "wobble": metres; 0 = still (Tefa 2026-12-06: "i need them to be still")
            time.sleep(0.01)
        inp = I.Input().mode(poses="pass", buttons="pass"); I.write(inp)
        print("puppet stopped")
    elif act == "set":
        d = load()
        for kv in sys.argv[2:]:
            k, v = kv.split("=", 1)
            d[k] = [float(x) for x in v.split(",")] if "," in v else float(v)
        save(d); print({k: d[k] for k in ("right", "left", "lg", "rg", "lt", "rt", "b")})
    elif act == "tap":
        d = load(); d[sys.argv[2]] = 1; save(d); time.sleep(float(sys.argv[3]) if len(sys.argv) > 3 else 0.25)
        d = load(); d[sys.argv[2]] = 0; save(d); print("tapped", sys.argv[2])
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
