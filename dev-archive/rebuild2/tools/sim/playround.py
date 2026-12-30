"""playround.py -- the checks of the 2026-12-24 night that no other script had, each about a minute, by the robot's own hands:
    python playround.py holsters          RE8-160: every spot, the gun in hand put away and drawn again (needs the church save's slots:
                                          right shoulder = LEMI, right hip = M1897, left shoulder = knife; left hip = empty or any gun)
    python playround.py trip              DC-007: the LEMI put in its holster with its magazine in the hand, drawn again, a fresh one in:
                                          does the magazine sit in the same seat as before (mm and degrees)?
    python playround.py bhold             RE8-246: B 0.12 s = a tap (the magazine drops), B 0.6 s = the tablets, and then no drop
    python playround.py tabletpick [folder]  RE8-246 T4: B held and the hand moved lights that holster's tablet, B let go takes its weapon
    python playround.py size [folder]     RE8-111: the weapon half and one and a half times as big (log line, a picture of each)
    python playround.py spheres           RE8-219 / RE8-238: a sphere on the body and one in the world: made, found, and the left hand stops there
    python playround.py menus [folder]    DC-005: a menu open, RG at the right hip: no weapon change
    python playround.py bomb <item>       DC-006: a throwable in hand, RG at the knife's spot: the knife comes at once
    python playround.py bombhip <item>    RE8-260 / 261 / 262: a throwable put away and drawn at the left hip by RG; RG never throws, RT held and let go does
    python playround.py menubutton [n]    RE8-256: the menu button n times (12), each opens the pause menu
Needs Village in play on the OpenXR Simulator (puppet.py run, robot_boot_slot.sh church-lemi) and evp.py run; the app closed.
Every settings file it changes is put back byte for byte (it says so).
"""
import json, math, os, sys, time
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import evp, maground as M, rackround as R

HOLD_R = [0.08, 1.42, -0.27]
bad = []


def check(ok, say):
    print("%s  %s" % ("ok  " if ok else "FAIL", say), flush=True)
    if not ok: bad.append(say)
    return ok


def log_len(): return sum(1 for _ in open(R.LOG, "rb"))
def log_since(n0, *words):
    out = []
    with open(R.LOG, "rb") as f:
        for i, l in enumerate(f):
            if i >= n0 and any(w.encode() in l for w in words): out.append(l.decode("utf-8", "replace").split("[visceral-re8] ")[-1].strip())
    return out


def gun(item, wait=5.0):
    d = evp.load(); M.say(cmd="gun:%d" % item, cmd_seq=int(d.get("cmd_seq", 0)) + 1, puppet=0, lg=0, zone="", pose=None)
    R.pup("hold", "village"); time.sleep(wait)
    # 2026-12-30: evp.py run was not going, no gun was changed, and "M1911: its magazine is out" passed on the LEMI. So: is it the gun asked for?
    want = next((g for g in M.GUNS if g[1] == item), None); s = evp.fresh_state(0.3)
    if want and s.get("gun") != want[2]: check(False, "the %s was asked for, in hand is %s: nothing below is about the %s" % (want[0], s.get("gunname") or "nothing", want[0])); return False
    return True


def right(room, s=0.5): R.pup("glide", "right", "%.3f,%.3f,%.3f" % tuple(room), str(s)); time.sleep(s + 0.35)


def spots():
    v = [float(x) for x in open(os.path.join(evp.DATA, "holsters.txt")).read().split()[:16]]
    return [[v[4 * i] / 100, 1.7 + v[4 * i + 1] / 100, -v[4 * i + 2] / 100] for i in range(4)]     # the head stands at 0, 1.7, 0 and looks along -z


def grip_at(spot):
    """RG at that holster, the hand back in front; what is in hand then, and the mod's own words"""
    n0 = log_len(); right(spot); R.pup("tap", "rg", "0.15"); time.sleep(0.6); right(HOLD_R); time.sleep(1.4)
    return evp.fresh_state(), log_since(n0, "holsters: RG", "gunpick:")


def rel(s):
    """the magazine in the gun's own space: metres and a quaternion"""
    g, m = s["gun_w"], s["mag_w"]; gi = [-g[3], -g[4], -g[5], g[6]]
    p = R.qrot(gi, [m[k] - g[k] for k in range(3)]); a, b = gi, m[3:7]
    q = [a[3] * b[0] + a[0] * b[3] + a[1] * b[2] - a[2] * b[1], a[3] * b[1] - a[0] * b[2] + a[1] * b[3] + a[2] * b[0],
         a[3] * b[2] + a[0] * b[1] - a[1] * b[0] + a[2] * b[3], a[3] * b[3] - a[0] * b[0] - a[1] * b[1] - a[2] * b[2]]
    return p, q


def apart(x, y):
    dot = min(1.0, abs(sum(i * j for i, j in zip(x[1], y[1]))))
    return evp.dist(x[0], y[0]) * 1000, math.degrees(2 * math.acos(dot))


def palm_fit(m, row="mag"):
    """2026-12-26: where the PALM sits against the left command (zoneround.palm_offset: the zones measure the palm, about 5 cm
    beside the wrist). The wrist steered onto the magazine's small zone lands the palm in the slide's big one; it only ever
    worked while the hand wall's old fault (F-691) pushed the palm across."""
    import zoneround as Z
    Z.load_helpers()
    o, how = Z.palm_offset(m, [row]); print("      the hand is steered by " + how)
    return o


def dock_mag(m, o=None):
    """the left PALM to the seated magazine from below, LG once it is in the zone; True when it holds it"""
    if o is None: o = palm_fit(m)
    z, _ = R.zone_room(m, "mag"); hand = [z[k] - o[k] for k in range(3)]; hand[1] -= 0.10; R.glide(hand, 0.8)
    import zoneround as Z
    def mag_cm():
        evp.fresh_state(0.3); q = next((q for q in Z.read_zstate().get("zones", []) if q.get("key") == "mag"), {})
        return q.get("hand_cm", 99.0), q.get("r_cm", 4.6)
    last = 99.0
    for _ in range(20):                                  # up until the game's own distance says the palm is well inside (or past its nearest)
        hand[1] += 0.01; R.glide(hand, 0.2)
        d, r = mag_cm()
        if d <= r * 0.7: break
        if d > last + 0.05: hand[1] -= 0.01; R.glide(hand, 0.2); break
        last = d
    R.pup("set", "lg=1"); time.sleep(0.8)
    return evp.fresh_state().get("dock") == 4, hand


def into_well(m):
    well, _ = R.zone_room(m, "well"); hand = list(well); R.glide(hand, 0.8)
    for _ in range(12):
        s = evp.fresh_state(0.4)
        if s.get("mag") != 2: break
        z = next(z for z in s["zones"] if z["id"] == "well")
        mr, wr = evp.to_room(m, s["mag_w"][:3]), evp.to_room(m, z["w"]); hand = [hand[k] + 1.6 * (wr[k] - mr[k]) for k in range(3)]; R.glide(hand, 0.35)
    time.sleep(1.2)


def holsters():
    rs, rh, lh, ls = spots(); gun(97158149)
    s = evp.fresh_state(); check(s.get("gun") == 3046, "start: the LEMI in hand (%s)" % s.get("gunname"))
    steps = [(rs, "right shoulder", "", "the LEMI put away"), (rs, "right shoulder", "LEMI", "the LEMI drawn"), (rh, "right hip", "M1897", "the shotgun drawn with the LEMI in hand"),
             (rh, "right hip", "", "the shotgun put away"), (rh, "right hip", "M1897", "the shotgun drawn"), (lh, "left hip", "?", "the left hip"),
             (ls, "left shoulder", None, "the knife's spot"), (ls, "left shoulder", None, "the knife's spot again"), (rs, "right shoulder", "LEMI", "the LEMI drawn last")]
    for spot, name, want, say in steps:
        s, words = grip_at(spot); have = s.get("gunname") if s.get("gun", 0) > 0 else ""
        text = "%s, RG at the %s: in hand '%s' | %s" % (say, name, have, " / ".join(w[:150] for w in words if "asked of" not in w)[:330])
        if want == "?":      # Village fills a free quick slot with the next gun it is given (seen 2026-12-25: the M1911), so: a gun there comes out, none there = nothing changes
            there = next((w.split("(")[1].split(";")[0] for w in words if "quick slot" in w and "asked the weapon change" in w), "")
            want = there or "M1897"; text = ("a gun is there: " if there else "an empty spot changes nothing: ") + text
        if want is None: print("      " + text)
        else: check((want == "" and not have) or (want != "" and want.lower() in (have or "").lower()), text)


def trip():
    gun(97158149); m = R.hand_map(); R.pup("hold", "village"); time.sleep(1.5); rs = spots()[0]
    s = evp.fresh_state(); check(s.get("mag") == 0, "start: the magazine is in (%s)" % s.get("mag")); before = rel(s)
    ok, hand = dock_mag(m); check(ok, "the left hand holds the seated magazine")
    R.pup("tap", "b", "0.12"); time.sleep(0.7)
    for _ in range(5): hand[1] -= 0.06; R.glide(hand, 0.2)
    check(evp.fresh_state().get("mag") == 2, "B, pulled down: the magazine is in the hand (%s)" % evp.fresh_state().get("mag"))
    s, _ = grip_at(rs); check(s.get("gun", 0) <= 0, "the LEMI in its holster with the magazine in the hand"); R.pup("set", "lg=0"); time.sleep(0.8)
    s, _ = grip_at(rs); check(s.get("gun") == 3046, "the LEMI drawn again, magazine state %s" % s.get("mag"))
    m = R.hand_map(); R.pup("hold", "village"); time.sleep(1.2)
    n0 = log_len(); R.glide([-0.20, 1.08, -0.02]); R.pup("set", "lg=1"); time.sleep(0.9); into_well(m); R.pup("set", "lg=0"); time.sleep(0.8); R.pup("hold", "village"); time.sleep(1.2)
    s = evp.fresh_state(); mm, deg = apart(before, rel(s))
    check(s.get("mag") == 0, "a fresh magazine is in (%s)" % s.get("mag")); check(mm < 1.0 and deg < 1.0, "its seat: %.2f mm and %.2f degrees from the old one" % (mm, deg))
    for l in log_since(n0, "reload:", "rack:")[-4:]: print("      log: " + l[:190])


def bhold():
    gun(97158149); s0 = evp.fresh_state(); check(s0.get("mag") == 0, "start: the LEMI's magazine is in")
    R.pup("set", "b=1"); time.sleep(0.7); s = evp.fresh_state(0.3); t = s["tablets"]; b = s["bbutton"]
    check(t["open"] and t["placed"] > 0, "B held: the tablets are open (%d pieces placed)" % t["placed"]); check(b["held"], "B counts as held (%.2f s)" % b["held_s"])
    if len(sys.argv) > 2:
        import gameshot; os.makedirs(sys.argv[2], exist_ok=True); gameshot.grab()[0].save(os.path.join(sys.argv[2], "tablets.png"))
    R.pup("set", "b=0"); time.sleep(0.8); s = evp.fresh_state()
    check(not s["tablets"]["open"], "let go: they are gone"); check(s.get("mag") == 0 and s["bbutton"]["taps"] == b["taps"], "and no magazine dropped (state %s)" % s.get("mag"))
    R.pup("tap", "b", "0.12"); time.sleep(2.2); s = evp.fresh_state()
    check(s["bbutton"]["taps"] == b["taps"] + 1, "a short B is a tap"); check(s.get("mag") in (1, 3, 4), "and the magazine dropped (state %s)" % s.get("mag"))
    R.pup("set", "b=1"); time.sleep(0.7); s = evp.fresh_state(0.3); check(s["tablets"]["open"], "B held with the magazine out: the tablets open too"); R.pup("set", "b=0"); time.sleep(0.8)
    m = R.hand_map(); R.pup("hold", "village"); time.sleep(1.0); R.glide([-0.20, 1.08, -0.02]); R.pup("set", "lg=1"); time.sleep(0.9); into_well(m); R.pup("set", "lg=0"); R.pup("hold", "village"); time.sleep(1.0)
    check(evp.fresh_state().get("mag") == 0, "the magazine back in for the next test")


def tabletpick():
    import gameshot
    folder = sys.argv[2] if len(sys.argv) > 2 else None
    if folder: os.makedirs(folder, exist_ok=True)
    way = [(6, 6), (6, -6), (-6, -6), (-6, 6)]; names = ["right shoulder", "right hip", "left hip", "left shoulder"]      # holsters.h TABLE's order, cm
    def to(a, u, t=0.3): right([HOLD_R[0] + a / 100, HOLD_R[1] + u / 100, HOLD_R[2]], t)
    def tab(): return evp.fresh_state(0.35)["tablets"]
    def grab(n):
        if folder: gameshot.grab()[0].save(os.path.join(folder, n + ".png"))
    def let_go():
        n0 = log_len(); R.pup("set", "b=0"); time.sleep(0.4); right(HOLD_R); time.sleep(1.6); s = evp.fresh_state()
        return s, (s.get("gunname") if s.get("gun", 0) > 0 else "") or "", " / ".join(w[:150] for w in log_since(n0, "tablets:", "holsters: the tablet", "gunpick:"))[:360]
    gun(97158149); s = evp.fresh_state(); check(s.get("gun") == 3046 and s.get("mag") == 0, "start: the LEMI in hand, its magazine in")
    R.pup("set", "b=1"); time.sleep(0.6); t = tab(); has = [w != 0 for w in t["weapons"]]; print("      weapons in the four slots:", t["weapons"])
    check(t["open"] and t["lit"] == -1, "B held, the hand still: open, nothing lit (%s)" % t["lit"]); grab("0-open")
    to(2, 2); check(tab()["lit"] == -1, "2.8 cm away: still nothing lit")
    for i, (a, u) in enumerate(way):
        to(a, u); t = tab(); check(t["lit"] == (i if has[i] else -1), "towards the %s: lit %d, %s" % (names[i], t["lit"], "a weapon is there" if has[i] else "empty, so nothing")); grab("%d-%s" % (i + 1, names[i].replace(" ", "-")))
    to(0, 0); check(tab()["lit"] == -1, "back in the middle: nothing lit"); s, have, words = let_go()
    check(have == "LEMI" and not s["tablets"]["open"], "let go there: nothing taken, in hand '%s' | %s" % (have, words))
    for i, want, say in ((1, "M1897", "the right hip's: the shotgun"), (1, "", "again: the shotgun is put away"), (0, "LEMI", "the right shoulder's: the LEMI")):
        R.pup("set", "b=1"); time.sleep(0.6); to(*way[i]); s, have, words = let_go()
        check((have == "") if want == "" else want in have, "%s: in hand '%s' | %s" % (say, have, words))
    check(evp.fresh_state().get("mag") == 0, "the LEMI's magazine never dropped")


class Files:
    """settings files changed for a test and put back byte for byte"""
    def __init__(self, *names): self.old = {os.path.join(evp.DATA, n): open(os.path.join(evp.DATA, n), "rb").read() for n in names}
    def __enter__(self): return self
    def write(self, name, obj):
        p = os.path.join(evp.DATA, name)
        with open(p, "w", encoding="utf-8") as f: json.dump(obj, f)
        t = os.path.getmtime(p) + 1; os.utime(p, (t, t))
    def json(self, name): return json.loads(self.old[os.path.join(evp.DATA, name)].decode("utf-8-sig"))
    def __exit__(self, *a):
        for p, b in self.old.items(): open(p, "wb").write(b)
        time.sleep(1.2); print("files back:", all(open(p, "rb").read() == b for p, b in self.old.items()))


def size():
    import gameshot
    folder = sys.argv[2] if len(sys.argv) > 2 else None
    if folder: os.makedirs(folder, exist_ok=True)
    gun(97158149)
    # aim_live.json is the app's fast file and wins for the weapon it names (visceral_re8_aim.lua): both are written, as the app does
    with Files("zones.json", "aim_live.json") as f:
        def put(pc):
            z = f.json("zones.json"); aim = z.setdefault("3046", {}).setdefault("aim", {}); aim["size"] = pc
            f.write("zones.json", z); f.write("aim_live.json", {"gun": 3046, "aim": aim})
        for pc in (0, 50, -50):
            n0 = log_len(); put(pc); time.sleep(2.0); words = log_since(n0, "size ")
            if pc: check(any("size %+d%%" % pc in w and "COULD NOT" not in w for w in words), "size %+d %%: %s" % (pc, (words or ["no log line"])[-1][:120]))
            s = evp.fresh_state(); zz = {z["id"]: evp.dist(z["w"], s["gun_w"][:3]) * 100 for z in s["zones"]}
            print("      the zones from the gun's middle, cm:", {k: round(v, 1) for k, v in zz.items()})
            if folder: gameshot.grab()[0].save(os.path.join(folder, "size%+d.png" % pc))
        n0 = log_len(); put(0); time.sleep(2.0)
        check(any("size +0%" in w for w in log_since(n0, "size ")), "back to its own size")


def spheres():
    gun(97158149); R.pup("set", "lg=0")
    with Files("solids.json") as f:
        at = [-0.30, 1.25, -0.40]; R.glide(at, 0.6); time.sleep(0.6); free = evp.fresh_state()["lhand_w"][:3]
        R.glide([-0.55, 1.05, -0.20], 0.6)
        f.write("solids.json", {"sel": 0, "node": -1, "show": True, "spheres": [
            {"name": "test world", "on": "world", "x": 0, "y": 0, "z": 0, "wx": free[0], "wy": free[1], "wz": free[2], "r": 0.06, "len": 0, "yaw": 0, "pitch": 0, "nodes": []},
            {"name": "test chest", "on": "Spine_2", "x": 0, "y": 0, "z": 0, "r": 0.13, "len": 0, "yaw": 0, "pitch": 0, "nodes": []}]})
        time.sleep(1.5); s = evp.fresh_state()["solids"]
        check(s["n"] == 2 and s["world_near"] == 1, "both spheres are read (%s)" % {k: s[k] for k in ("n", "shapes", "world_near", "sel_ok")})
        check(s["sel_ok"] and evp.dist(s["sel_at"], free) < 0.01, "the world sphere stands where it was made (%.1f mm off)" % (evp.dist(s["sel_at"], free) * 1000))
        R.glide(at, 1.0); time.sleep(0.8); s = evp.fresh_state(); off = evp.dist(s["lhand_w"][:3], free) * 100
        check(max(s["solids"]["push_mm"]) > 5, "the left hand is pushed out of it: %s mm, the drawn hand now %.1f cm from where it stood free" % (s["solids"]["push_mm"], off))
        d = f.json("solids.json"); R.glide([-0.55, 1.05, -0.20], 0.6)
        f.write("solids.json", {"sel": 0, "node": -1, "show": True, "spheres": [{"name": "test chest", "on": "Spine_2", "x": 0, "y": 0, "z": 0, "r": 0.13, "len": 0, "yaw": 0, "pitch": 0, "nodes": []}]})
        time.sleep(1.5); s = evp.fresh_state(); so = s["solids"]; up = so["sel_at"][1] - s["body_w"][1]
        check(so["sel_ok"] and 0.8 < up < 1.6, "the chest sphere hangs on the body, %.2f m above the feet" % up)
        m = R.hand_map(); chest = evp.to_room(m, so["sel_at"]); R.glide([chest[0] - 0.05, chest[1], chest[2] - 0.08], 1.0); time.sleep(0.8); s = evp.fresh_state()
        check(max(s["solids"]["push_mm"]) > 5, "the left hand stops at the chest: pushed %s mm" % s["solids"]["push_mm"])
    R.pup("hold", "village")


def menus():
    """DC-005: with a menu open, RG at the right hip's spot must do nothing (the picture says which menu it was)"""
    import gameshot
    folder = sys.argv[2] if len(sys.argv) > 2 else None; rh = spots()[1]
    if folder: os.makedirs(folder, exist_ok=True)
    gun(97158149); check(evp.fresh_state().get("gun") == 3046, "start: the LEMI in hand")
    for button in ("menu", "y"):
        R.pup("tap", button, "0.12"); time.sleep(2.2); s = evp.fresh_state()
        if folder: gameshot.grab()[0].save(os.path.join(folder, "menu-%s.png" % button))
        print("      %s pressed: the mod says in play: %s" % (button, s["bbutton"]["managing"]))
        s, words = grip_at(rh); print("      RG at the right hip: in hand %s | %s" % (s.get("gunname"), " / ".join(w[:140] for w in words)[:300]))
        if folder: gameshot.grab()[0].save(os.path.join(folder, "menu-%s-after-the-grip.png" % button))
        R.pup("tap", "x", "0.12"); time.sleep(2.0); s = evp.fresh_state()
        if folder: gameshot.grab()[0].save(os.path.join(folder, "menu-%s-closed.png" % button))
        check(s.get("gun") == 3046 and s["bbutton"]["managing"], "%s: closed again, still the LEMI (in hand: %s, in play: %s)" % (button, s.get("gunname"), s["bbutton"]["managing"]))
        if s.get("gun") != 3046: gun(97158149)


def bomb():
    """DC-006: a throwable (its item number as the second word) in hand, RG at the knife's spot: the knife comes, at once"""
    item = int(sys.argv[2]); ls = spots()[3]; gun(item, 6.0); s = evp.fresh_state()
    check(s.get("gun", 0) > 0 or s.get("gunname"), "start: in hand %s (%s)" % (s.get("gunname"), s.get("gun")))
    s, words = grip_at(ls); check("knife" in (s.get("gunname") or "").lower(), "RG at the knife's spot: in hand '%s' | %s" % (s.get("gunname"), " / ".join(w[:150] for w in words if "asked of" not in w)[:330]))
    s, words = grip_at(ls); check(s.get("gun", 0) <= 0, "again: the knife goes back (in hand '%s')" % s.get("gunname"))


def name(): return evp.fresh_state(0.1).get("gunname") or ""


def stays(want, secs):
    """is that thing in hand all the time for so long (a thrown bomb is gone after 0.3 to 1.5 s)"""
    end = time.time() + secs; bad_at = None
    while time.time() < end and bad_at is None:
        if name() != want: bad_at = "'%s' after %.1f s" % (name(), secs - (end - time.time()))
    return bad_at is None, bad_at or "all the time"


def free_spot(slot):
    """whatever an earlier check left in this quick slot, out of it (q_freespot.lua): Up, Right, Down, Left = right shoulder, right hip, left hip, left shoulder"""
    import probe
    return probe.run(open(os.path.join(os.path.dirname(os.path.abspath(__file__)), "q_freespot.lua"), encoding="utf-8").read().replace('"Down" --[[SPOT]]', '"%s"' % slot)).strip().split("\n")[-1]


def bombhip():
    """RE8-260: a throwable (its item number as the second word) put away and drawn by RG at the left hip never goes off; thrown from the
    front by RG it does not either, by RT held and let go it does (RE8-262), and a gun drawn right after has its parts (RE8-261)"""
    item = int(sys.argv[2]); lh = spots()[2]; gun(97158149, 2.5); print("      " + free_spot("Down")); gun(item, 4.0); it = name(); check(it not in ("", "LEMI"), "start: in hand '%s'" % it)
    # 2026-12-26 (RE8-275): a quick slot holding a bomb counts as EMPTY for the grip (bombs come by the long grip at their own spot and
    # by their cards), so RG at the left hip no longer puts this one away or draws it: both presses must leave it in the hand.
    n0 = log_len(); right(lh); R.pup("tap", "rg", "0.15"); time.sleep(1.0); empty = any("counted as empty" in l or "is empty: nothing done" in l for l in log_since(n0, "holsters: RG"))
    if empty:
        check(name() == it, "RG 0.15 s at the left hip: the bomb's slot counts as empty, it stays in the hand ('%s')" % name())
        R.pup("tap", "rg", "0.80"); time.sleep(1.4); check(name() == it, "RG 0.80 s there: the same ('%s')" % name()); right(HOLD_R); time.sleep(0.8)
    for hold in (() if empty else (0.15, 0.8)):
        right(lh); R.pup("tap", "rg", "%.2f" % hold); time.sleep(hold); ok, w = stays("", 2.0)
        if name() not in ("", it):   # 2026-12-25: the spot belongs to another gun (one given earlier took the quick slot): RG draws that one, rightly
            print("NOT RUN: the left hip holds '%s', not the throwable: run this check first, from a fresh save" % name()); bad.append("not run"); return
        check(not name(), "RG %.2f s at the left hip: put away (in hand '%s')" % (hold, name()))
        R.pup("tap", "rg", "%.2f" % hold); time.sleep(hold + 0.5); ok, w = stays(it, 3.0); check(ok, "RG %.2f s again: drawn and it stays: %s" % (hold, w))
        right(HOLD_R); ok, w = stays(it, 1.0); check(ok, "... and with the hand back in front: %s" % w)
    R.pup("tap", "rg", "0.40"); time.sleep(0.4); ok, w = stays(it, 3.0); check(ok, "RG in front, let go: NOT thrown (RE8-262): %s" % w)
    n0 = log_len(); R.pup("set", "rt=1"); ok, w = stays(it, 1.2); check(ok, "RT held in front: it stays in the hand while the trigger is down: %s" % w)   # not "tap": that comes back after the release
    R.pup("set", "rt=0"); ok, w = stays(it, 3.0); check(not ok, "RT let go: thrown (%s)" % w)
    gun(97158149, 0.6); s = evp.fresh_state(0.2); check(s.get("gun") == 3046 and s.get("mag") == 0, "the LEMI at once after it: '%s', magazine state %s" % (s.get("gunname"), s.get("mag")))
    rest = log_since(n0, "resting"); check(not rest, "no look-up rests after the throw %s" % rest[:2])


def menubutton():
    """RE8-256: the menu button N times (the second word, default 12), each must open the pause menu"""
    n = int(sys.argv[2]) if len(sys.argv) > 2 else 12; good = 0
    for i in range(n):
        R.pup("tap", "menu", "0.12"); time.sleep(1.6)
        if not evp.fresh_state()["bbutton"]["managing"]: good += 1; R.pup("tap", "x", "0.12"); time.sleep(1.4)
        else: print("      press %d: no pause menu" % (i + 1))
    check(good == n, "the pause menu opened %d times of %d" % (good, n))


if __name__ == "__main__":
    what = sys.argv[1] if len(sys.argv) > 1 else ""
    todo = {"holsters": holsters, "trip": trip, "bhold": bhold, "tabletpick": tabletpick, "size": size, "spheres": spheres, "menus": menus, "bomb": bomb, "bombhip": bombhip, "menubutton": menubutton}.get(what)
    if todo is None: print(__doc__); sys.exit()
    kept = M.keep_learned()
    try: todo()
    finally: R.pup("set", "lg=0", "rg=0", "b=0"); M.put_learned_back(kept)
    print("PASS" if not bad else "FAIL: %d of the checks" % len(bad))
