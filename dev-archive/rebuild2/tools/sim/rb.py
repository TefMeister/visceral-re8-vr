"""rb.py -- robot steps for rebuild 2 on the simulator (2026-12-02). Needs puppet.py run going.
    rb.py shot <out.png>              the simulator's picture
    rb.py zone <key>                  the game's own distance for that Grip Zones row, cm (zones_state.json)
    rb.py seek <key> [stop_cm]        walk the LEFT controller until that row's distance is under stop_cm (default 4)
"""
import json, os, subprocess, sys, time
sys.path.insert(0, os.path.expanduser("~/github-backups/_lanes-next-wt/plugins/lanes/tools/vrbench"))
HERE = os.path.dirname(os.path.abspath(__file__))
STATE = r"C:\Steam\steamapps\common\Resident Evil Village BIOHAZARD VILLAGE\reframework\data\visceral_re8\zones_state.json"
def zone(key):
    time.sleep(0.6)                                   # the game writes the file four times a second
    for _ in range(20):
        try:
            for z in json.load(open(STATE)).get("zones", []):
                if z.get("key") == key: return z.get("hand_cm")
            return None
        except Exception: time.sleep(0.05)
def left():
    return json.load(open(os.path.join(HERE, "puppet_cmd.json")))["left"]
def put(p):
    subprocess.run([sys.executable, os.path.join(HERE, "puppet.py"), "glide", "left", ",".join("%.4f" % v for v in p[:3]), "0.25"], capture_output=True)
if __name__ == "__main__":
    if sys.argv[1] == "shot":
        import vb_sim
        print(vb_sim.screenshot(sys.argv[2]))
    elif sys.argv[1] == "zone":
        print(zone(sys.argv[2]))
    elif sys.argv[1] == "seek":
        key, stop = sys.argv[2], float(sys.argv[3]) if len(sys.argv) > 3 else 4.0
        p = left(); best = zone(key); step = 0.06
        while best is not None and best > stop and step >= 0.01:
            improved = False
            for ax in range(3):
                for sgn in (1, -1):
                    q = list(p); q[ax] += sgn * step; put(q); d = zone(key)
                    if d is None: print("the row is gone (the game took it): at", [round(v, 3) for v in q]); sys.exit(0)
                    if d < best - 0.3: best, p, improved = d, q, True; break
                if improved: break
            if not improved: step /= 2; put(p)
        print("best %s cm at left %s" % (best, [round(v, 3) for v in p[:3]]))
