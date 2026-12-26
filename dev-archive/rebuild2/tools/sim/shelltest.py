"""shelltest.py -- RE8-207 (2026-12-19): ONE SHELL INTO THE SHOTGUN BY THE ROBOT'S LEFT HAND. The robot's left controller is
walked into the ammo pouch by the distance the mod reports (shells.pouch_d), LG is pressed (a shell in the hand), then it
is walked to the loading port by shells.port_d until the shell slides in; the rounds are read before and after.
    python shelltest.py run [pictures-prefix]      one shell; with a prefix, pictures of the shell in the hand on the way
    python shelltest.py two [all|control|back|both|lgoff|away] [pictures-prefix]
                                                   RE8-296: two shells from one grab, both in by themselves; PASS / FAIL lines.
                                                   Each from its own fresh start; set the counts first for the edge cases
                                                   (one carried; room for one; a full gun; an empty gun for the pump)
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

# ---- RE8-296 (2026-12-26): TWO SHELLS FROM ONE GRAB, BOTH IN BY THEMSELVES. Each case prints PASS / FAIL lines and a count.
SLIDE_S, BETWEEN_S = 0.45, 0.25      # shells.txt's numbers 8 and 11 as shipped (the test says so when the file differs)
RESULT = {"pass": 0, "fail": 0}
def judge(ok, what):
    RESULT["pass" if ok else "fail"] += 1
    print("  %s  %s" % ("PASS" if ok else "FAIL", what)); return ok

def to_port(mode):
    """the shell(s) held: steer onto the port by the measured response; `mode` acts the moment the first slide is seen. -> saw it slide"""
    import numpy as np
    def shell():
        st = evp.fresh_state(0.3)["shells"]; return st, np.array(st["shell_w"][:3]), np.array(st["port_w"])
    pcmd(follow=0); time.sleep(0.8)
    l0 = np.array(left()[:3]); _, s0, _ = shell(); M = np.zeros((3, 3))
    for k in range(3):
        l = l0.copy(); l[k] += 0.05; pcmd(left=list(l) + [0, 0]); _, s1, _ = shell(); M[:, k] = (s1 - s0) / 0.05
    pcmd(left=list(l0) + [0, 0]); time.sleep(0.6)
    for i in range(14):
        shs, sp, pp = shell()
        if shs["st"] != 1:
            if mode == "lgoff": pcmd(lg=0); print("  LG let go, the first shell at the port")
            if mode == "away":
                l = left(); l[0] -= 0.40; pcmd(left=l); print("  the left controller taken 40 cm away, the first shell at the port")
            return True
        d = np.linalg.lstsq(M, pp - sp, rcond=None)[0]
        pcmd(left=list(np.array(left()[:3]) + d * 0.8) + [0, 0])
    return False

def two(mode="both", prefix=None):
    """one grab. mode: both (LG kept), lgoff (LG let go at the port), away (the hand taken away at the port), back (LG let go
    before the port), control (LG never pressed: nothing may change)"""
    print("== shelltest two: %s" % mode)
    b = sh(); loaded, carried, cap = b.get("loaded", -1), b.get("carried", -1), b.get("cap", -1)
    if "n" not in b: print("  this build's state has no shell count: not the two-shells build"); return
    want = max(0, min(2, carried, cap - loaded)) if min(loaded, carried, cap) >= 0 else 1
    print("  the setup found: loaded %s of %s, carried %s -> a grab should take %d; the second shell's copy ready: %s" % (loaded, cap, carried, want, b.get("copy2")))
    pcmd(lg=0, lt=0, rt=0, wobble=0.002, left=[-0.30, 1.10, -0.10, 0, 0]); time.sleep(1.0)
    if mode == "control":
        time.sleep(1.0); s = sh()
        judge(s.get("st") == 0 and s.get("loaded") == loaded and s.get("carried") == carried and s.get("grabs") == b.get("grabs"), "no LG at the pouch: nothing taken, nothing loaded (loaded %s, carried %s)" % (s.get("loaded"), s.get("carried")))
        return
    pcmd(lg=1); time.sleep(0.8); s = sh()
    judge(s.get("n") == want and (want == 0 or s.get("grabs") == b.get("grabs", 0) + 1), "LG at the pouch: %s in the hand from ONE grab (wanted %d)" % (s.get("n"), want))
    if want == 0:
        judge(s.get("st") == 0, "a full gun or no shells: the state stays 0"); pcmd(lg=0); return
    if want == 2:
        s2, s1 = s.get("shell2_w"), s.get("shell_w")
        gap = evp.dist(s2, s1[:3]) * 100.0 if s2 else -1.0
        if b.get("copy2"): judge(s2 is not None and 1.5 <= gap <= 3.0, "the second shell is there, %.1f cm beside the first (1.5 to 3)" % gap)
        else: print("  NOTE  the second shell's copy was not made yet: two are counted, one is drawn (by design)")
        if prefix:
            import gunview
            gunview.shot(prefix + "-two-in-hand", ["left", "bottom", "front"], 22, [0, 15, 160])
    if mode == "back":
        pcmd(lg=0); time.sleep(0.8); s = sh()
        judge(s.get("st") == 0 and s.get("n") == 0 and s.get("loaded") == loaded and s.get("carried") == carried, "LG let go before the port: all back, nothing spent")
        return
    slid = to_port(mode)
    judge(slid, "the first shell reached the port and began to slide")
    time.sleep(SLIDE_S * 2 + BETWEEN_S + 1.2); s = sh()
    pcmd(follow=1); evp.head(evp.load(evp.MAP, {}).get("home", evp.HOME_HEAD))
    judge(s.get("loaded") == loaded + want and s.get("carried") == carried - want, "loaded +%d and carried -%d (now %s and %s)" % (want, want, s.get("loaded"), s.get("carried")))
    judge(s.get("in") == b.get("in", 0) + want, "the mod counted %d round(s) in" % want)
    seq = s.get("seq", "")
    judge(seq == ("12320" if want == 2 else "120"), "the order of states was %s (wanted %s: hand, slide%s, none)" % (seq, "12320" if want == 2 else "120", ", between, slide" if want == 2 else ""))
    if want == 2:
        t = s.get("t_in", [-1, -1]); apart = t[1] - t[0]
        judge(abs(apart - (SLIDE_S + BETWEEN_S)) < 0.05, "the two rounds were asked %.2f s apart (wanted %.2f, within two pictures)" % (apart, SLIDE_S + BETWEEN_S))
    judge(s.get("st") == 0 and s.get("pending") == 0, "it ended: state 0, nothing still on its way")
    cmd = json.load(open(CMD))
    judge(float(cmd.get("lt", 0)) == 0 and float(cmd.get("rt", 0)) == 0, "no trigger was pressed at any time (LT and RT stayed 0)")
    if loaded == 0:
        pump = (evp.state().get("rack") or {}).get("pump")
        judge(pump is True, "into an empty gun: the pump is due after both (rack.pump %s); the log must hold ONE 'first round into an empty gun' line" % pump)
    pcmd(lg=0)

def two_all(prefix=None):
    for m in ("control", "back", "both", "lgoff", "away"):
        two(m, prefix if m == "both" else None); time.sleep(1.5)
    print("shelltest two: %d passed, %d failed" % (RESULT["pass"], RESULT["fail"]))

if __name__ == "__main__":
    a = sys.argv[1:]
    if a and a[0] == "run": run(a[1] if len(a) > 1 else None)
    elif a and a[0] == "two":
        if len(a) > 1 and a[1] != "all": two(a[1], a[2] if len(a) > 2 else None); print("shelltest two: %d passed, %d failed" % (RESULT["pass"], RESULT["fail"]))
        else: two_all(a[2] if len(a) > 2 else None)
    else: print(__doc__)
