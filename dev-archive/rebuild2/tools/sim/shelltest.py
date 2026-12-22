"""shelltest.py -- RE8-207 (2026-12-19): ONE SHELL INTO THE SHOTGUN BY THE ROBOT'S LEFT HAND. The robot's left controller is
walked into the ammo pouch by the distance the mod reports (shells.pouch_d), LG is pressed (a shell in the hand), then it
is walked to the loading port by shells.port_d until the shell slides in; the rounds are read before and after.
    python shelltest.py run [pictures-prefix]      one shell; with a prefix, pictures of the shell in the hand on the way
Needs: a pump shotgun in hand, shells carried, puppet.py run, the app's puppet OFF (`python evp.py set puppet=0`).
"""
import json, os, sys, time
HERE = os.path.dirname(os.path.abspath(__file__)); sys.path.insert(0, HERE)
import evp
CMD = os.path.join(HERE, "puppet_cmd.json")

def pcmd(**kw):
    d = json.load(open(CMD)); d.update(kw); json.dump(d, open(CMD, "w"))
def left(): return list(json.load(open(CMD))["left"])
def sh(): return (evp.fresh_state(0.25).get("shells") or {})

def descend(key, stop, steps=(0.06, 0.03, 0.015, 0.008), rounds=40):
    """walk the left controller so the state's shells[key] goes down, until stop(s) or no step helps"""
    s = sh(); best = s.get(key, -1)
    if best < 0: print("no", key); return s
    for st in steps:
        moved = True
        while moved and rounds > 0:
            moved = False
            for axis in range(3):
                for sign in (1, -1):
                    rounds -= 1
                    l = left(); l[axis] += sign * st; pcmd(left=l)
                    s = sh(); d = s.get(key, -1)
                    if stop(s): return s
                    if 0 <= d < best - 0.002: best = d; moved = True; break
                    l[axis] -= sign * st; pcmd(left=l)
                if moved: break
        print("  %s %.3f m after steps of %.3f" % (key, best, st))
    return s

def run(prefix=None, moments=(2.0, 6.0, 10.0), views=("left", "bottom")):
    """the robot's left hand into the pouch, LG, then steered by a measured response (each controller axis nudged, the
    shell's move in the world read: the robot's room and the mod's room map need not line up) onto the port"""
    import numpy as np
    def shell():
        st = evp.fresh_state(0.8); sh = st["shells"]; return sh, np.array(sh["shell_w"][:3]), np.array(sh["port_w"])
    s = sh(); print("before: loaded %s carried %s" % (s.get("loaded"), s.get("carried")))
    pcmd(lg=0, wobble=0.002, left=[-0.30, 1.10, -0.10, 0, 0]); time.sleep(1.0)
    pcmd(lg=1); time.sleep(0.8)
    s = sh(); print("LG at the pouch: state %s (1 = a shell in the hand)" % s.get("st"))
    if s.get("st") != 1: return
    # the shell is held: from here the body is held still (the camera flies) and the robot's hands stay put in the room
    pcmd(follow=0); time.sleep(0.8)   # the hands stay put in the room; the camera (the head) moves alone (fly needs the app to own the left hand)
    if prefix:
        import gunview
        gunview.shot(prefix + "-in-hand", list(views) + ["front"], 22, [0, 15, 160])
    l0 = np.array(left()[:3]); _, s0, _ = shell(); M = np.zeros((3, 3))
    for k in range(3):
        l = l0.copy(); l[k] += 0.05; pcmd(left=list(l) + [0, 0]); _, s1, _ = shell(); M[:, k] = (s1 - s0) / 0.05
    pcmd(left=list(l0) + [0, 0]); time.sleep(0.6)
    t_in = None
    for i in range(12):
        shs, sp, pp = shell()
        if shs["st"] != 1: t_in = time.time(); break
        print("  step %d: the shell is %.1f cm from the port (the mod's own port_d %s)" % (i, float(np.linalg.norm(pp - sp)) * 100.0, shs.get("port_d")))
        d = np.linalg.lstsq(M, pp - sp, rcond=None)[0]
        pcmd(left=list(np.array(left()[:3]) + d * 0.8) + [0, 0])
    print("sliding in:", t_in is not None)
    if prefix and t_in is not None:
        import gunview
        for m in moments:
            while time.time() - t_in < m: time.sleep(0.05)
            gunview.shot("%s-slide-%02.0f" % (prefix, m), list(views), 22, [0, 15, 200])
    time.sleep(1.5); s = sh()
    pcmd(follow=1); evp.head(evp.load(evp.MAP, {}).get("home", evp.HOME_HEAD))
    print("after: state %s, loaded %s carried %s, taken %s in %s" % (s.get("st"), s.get("loaded"), s.get("carried"), s.get("taken"), s.get("in")))
    pcmd(lg=0)

if __name__ == "__main__":
    a = sys.argv[1:]
    if a and a[0] == "run": run(a[1] if len(a) > 1 else None)
    else: print(__doc__)
