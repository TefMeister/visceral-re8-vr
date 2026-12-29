"""accround.py -- 2026-12-27: the robot's check of Tefa's three answers of that day (RE8-230, RE8-227), about three minutes:
    python accround.py revolver [wolfsbane|handcannon]   a revolver in one hand, standing: ruled at 75 %, three shots inside the cone.
                                    It is given 4 rounds first (rackround.load): an empty one only clicks.
    python accround.py slide        the LEMI: a left hand on the SLIDE is one hand's 75 %; on the MAGAZINE it is both hands' 100 %
    python accround.py single       smooth.txt "single 0": a pistol's hand RAW, a shotgun's smoothed; the file put back after
    python accround.py              all three
Needs Village in play on the OpenXR Simulator (puppet.py run, robot_boot_slot.sh church-lemi) and evp.py run; the app closed.
The first clear fail of a part ends that part (Tefa 2026-12-26: no time spent after a fail).
"""
import os, sys, time
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import evp, playround as P, rackround as R

LEMI, WOLFSBANE, HANDCANNON, M1897 = 97158149, 331140406, 634755339, 2838037082
SMOOTH = os.path.join(evp.DATA, "smooth.txt")


def acc(wait=0.4): return evp.fresh_state(wait).get("accuracy") or {}


def shots(n, pct, what):
    """n shots, each read back: counted, and inside the cone the plugin names"""
    for i in range(n):
        a0 = acc(); R.pup("tap", "rt", "0.15"); time.sleep(1.6); a = acc()
        if not P.check(a.get("shots", 0) == a0.get("shots", 0) + 1, "%s, shot %d: counted (%s -> %s)" % (what, i + 1, a0.get("shots"), a.get("shots"))): return False
        cone = a.get("cone_deg", -1.0)
        if not P.check(a.get("pct") == pct and a.get("last_deg", 99.0) <= cone + 0.02, "%s, shot %d: %.0f %%, %.2f deg off the aim in a cone of %.2f" % (what, i + 1, a.get("pct", -1), a.get("last_deg", 99.0), cone)): return False
    return True


def revolver(only=None):
    for name, item, number in (("the M1851 Wolfsbane", WOLFSBANE, 3008), ("the Handcannon PZ", HANDCANNON, 3116)):
        if only and only not in name.lower(): continue
        P.gun(item); s = evp.fresh_state(1.0)
        if not P.check(s.get("gun") == number, "%s is in the hand (%s)" % (name, s.get("gun"))): continue
        print("      loaded for the check: " + R.load(4), flush=True)   # 2026-12-29: the church save's revolvers are empty: three pulls only clicked
        R.pup("set", "lg=0"); time.sleep(1.5); a = acc()
        if not P.check(a.get("on") is True and a.get("hold") == 0 and a.get("pct") == 75, "%s, one hand, standing: ruled, 75 %% (on %s, hold %s, %s %%)" % (name, a.get("on"), a.get("hold"), a.get("pct"))): continue
        shots(3, 75, name)


def slide():
    import zoneround as Z
    P.gun(LEMI); m = R.hand_map(); R.pup("hold", "village"); time.sleep(1.5)
    Z.load_helpers(); o, how = Z.palm_offset(m, ["part"]); print("      the hand is steered by " + how)
    z, _ = R.zone_room(m, "part"); R.glide([z[k] - o[k] for k in range(3)], 0.8); R.pup("set", "lg=1"); time.sleep(0.9)
    s = evp.fresh_state(); a = acc()
    if P.check(s.get("dock") in (2, 3), "the left hand holds the slide (dock %s)" % s.get("dock")):
        if P.check(a.get("hold") == 0 and a.get("pct") == 75, "a hand on the slide: ONE hand's 75 %% (hold %s, %s %%)" % (a.get("hold"), a.get("pct"))): shots(1, 75, "the slide held")
    R.pup("set", "lg=0"); time.sleep(0.8); R.pup("hold", "village"); time.sleep(1.2)
    ok, _ = P.dock_mag(m); a = acc()
    if P.check(ok, "the left hand holds the seated magazine"):
        if P.check(a.get("hold") == 2 and a.get("pct") == 100, "a hand on the magazine: both hands' 100 %% (hold %s, %s %%)" % (a.get("hold"), a.get("pct"))): shots(1, 100, "the magazine held")
    R.pup("set", "lg=0"); time.sleep(0.6); R.pup("hold", "village")


def single():
    old = open(SMOOTH, "rb").read() if os.path.exists(SMOOTH) else None
    try:
        P.gun(LEMI); time.sleep(1.0); n0 = P.log_len()
        open(SMOOTH, "w").write("right 4\nleft 4\nsingle 0\n"); time.sleep(3.5)
        got = P.log_since(n0, "smoothgate:")
        P.check(any("single-hand guns RAW" in l for l in got), "the file is read: the single-hand guns RAW")
        P.check(any("the gun hand is RAW (a single-hand gun" in l for l in got), "single 0, the LEMI in hand: the gun hand is RAW")
        n0 = P.log_len(); P.gun(M1897); time.sleep(1.5); got = P.log_since(n0, "smoothgate:")
        P.check(any("the gun hand is smoothed, strength 4.0 (M1897" in l for l in got), "single 0, the M1897 in hand: smoothed, strength 4")
        for l in got[-2:]: print("      log: " + l[:170])
    finally:
        if old is None:
            if os.path.exists(SMOOTH): os.remove(SMOOTH)
        else: open(SMOOTH, "wb").write(old)
        print("      smooth.txt is as it was (%s)" % ("no file" if old is None else "%d bytes" % len(old)))
    n0 = P.log_len(); P.gun(LEMI); time.sleep(3.5); got = P.log_since(n0, "smoothgate:")
    P.check(any("the gun hand is smoothed, strength 4.0 (LEMI" in l for l in got), "the file back: the LEMI's hand is smoothed again, strength 4")


if __name__ == "__main__":
    want = [a for a in sys.argv[1:] if a in ("revolver", "slide", "single")] or ["revolver", "slide", "single"]
    only = next((a for a in sys.argv[1:] if a in ("wolfsbane", "handcannon")), None)
    for w in want:
        print("-- " + w, flush=True)
        if w == "revolver": revolver(only)
        else: {"slide": slide, "single": single}[w]()
    print("ACCROUND %s (%d fail)" % ("PASS" if not P.bad else "FAIL", len(P.bad)))
    sys.exit(1 if P.bad else 0)
