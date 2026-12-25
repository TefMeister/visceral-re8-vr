"""gunsurvey.py -- RE8-140 (2026-12-14): CAN EACH GUN'S MOVING PART BE DRIVEN? Every gun in turn is given (if the case has
none) and taken in hand by script (q_gun.lua through probe.py), its part's move is put on frame 0 and on frame 60 as the
app's slider would (evp.json through the keeper), and the game's window is photographed both times from a flying head
beside the part. Per gun it prints: the joint the mod found, whether its rest is the bind place, the rows that got a
move, where the joint stands at both frames, and how much of the picture's middle changed between the two.

    python gunsurvey.py [name ...]     all the guns below, or only the named ones (M1911, W870, F2 ...)
Needs: the game in play with the probe in, puppet.py run, `python evp.py run` going, the app NOT open.
"""
import os, sys, time
HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
import evp, probe, partproof as P

GUNS = [("LEMI", 97158149, 3046), ("M1911", 2735256250, 3040), ("V61", 1157345091, 3047), ("USM-AI", 3132227914, 3124), ("STAKE", 3875003266, 3050),
        ("Samurai", 949611560, 3122), ("F2", 4186049118, 3042), ("WCX", 3003110346, 3049), ("Dragoon", 2146816802, 3125), ("SYG-12", 241847407, 3048),
        ("W870", 738899953, 3021), ("M1897", 2838037082, 3036), ("GM 79", 2576167331, 3023), ("Wolfsbane", 331140406, 3008), ("Handcannon PZ", 634755339, 3116)]

def qrot(q, v):
    x, y, z, w = q
    tx, ty, tz = 2 * (y * v[2] - z * v[1]), 2 * (z * v[0] - x * v[2]), 2 * (x * v[1] - y * v[0])
    return [v[0] + w * tx + (y * tz - z * ty), v[1] + w * ty + (z * tx - x * tz), v[2] + w * tz + (x * ty - y * tx)]

def fly_to(target_w, m, cm=32.0):
    import math
    g = evp.to_room(m, target_w)
    side = float(os.environ.get("SURVEY_SIDE", "-1"))     # -1 = from the left of the gun (the left hand's side), 1 = from its right
    h = [g[0] + side * cm / 100.0, g[1] + 0.08, g[2] + 0.02]
    dx, dy, dz = g[0] - h[0], g[1] - h[1], g[2] - h[2]
    yaw, pitch = math.degrees(math.atan2(-dx, -dz)), math.degrees(math.atan2(dy, math.hypot(dx, dz)))
    cur = evp.load(evp.MAP, {}).get("head", evp.HOME_HEAD)
    n = max(2, int(evp.dist(cur, h) / 0.15) + 1)
    for i in range(1, n + 1):
        evp.head([cur[j] + (h[j] - cur[j]) * i / n for j in range(3)] + [yaw, pitch]); time.sleep(0.12)

def changed(a, b):
    """the share of the picture's middle third whose pixels differ clearly between the two pictures, percent"""
    from PIL import ImageChops
    w, h = a.size
    box = (w // 3, h // 3, 2 * w // 3, 2 * h // 3)
    d = ImageChops.difference(a.crop(box).convert("L"), b.crop(box).convert("L"))
    hist = d.histogram()
    return 100.0 * sum(hist[25:]) / max(1, sum(hist))

def one(name, item, number, m):
    lua = open(os.path.join(HERE, "q_gun.lua"), encoding="utf-8").read().replace("0 --[[WANT]]", str(item))
    said = probe.run(lua).strip().splitlines()[-1]
    s = {}
    for _ in range(30):
        time.sleep(0.5); s = evp.state()
        if s.get("gun") == number and (s.get("part") or {}).get("joint") is not None and s.get("gun_w"): break
    if s.get("gun") != number: print("%-8s NOT IN HAND (%s)" % (name, said)); return
    time.sleep(2.5)                                  # the draw settles
    s = evp.fresh_state()
    part, moves = s.get("part") or {}, s.get("partmoves") or []
    zones = [z["id"] for z in s.get("zones", [])]
    if not part.get("ok") or not moves:
        print("%-8s joint '%s' ok %s, rows with a move %s, zones %s: NOTHING TO DRIVE" % (name, part.get("joint"), part.get("ok"), moves, zones)); return
    row, move = moves[0]["row"], moves[0]["move"]
    rest = s.get("part_rest") or [0, 0, 0]
    target = [s["gun_w"][i] + qrot(s["gun_w"][3:7], rest)[i] for i in range(3)]
    P.setcmd(fly=1, puppet=1, lg=0, zone=row, move=move, step=0); time.sleep(0.6)
    fly_to(target, m); time.sleep(0.8)
    s0 = evp.fresh_state(); import gameshot
    a, _ = gameshot.grab(); os.makedirs(P.PICS, exist_ok=True); a.save(os.path.join(P.PICS, "survey-%s-00.png" % name))
    P.setcmd(step=60); s1 = evp.fresh_state(1.0)
    b, _ = gameshot.grab(); b.save(os.path.join(P.PICS, "survey-%s-60.png" % name))
    P.setcmd(step=0, puppet=0, zone="", move=""); time.sleep(0.4)
    at0, at1 = s0.get("part_at"), s1.get("part_at")
    went = None if not at0 or not at1 else [round((at1[i] - at0[i]) * 1000, 1) for i in range(3)]
    print("%-8s joint '%s' (rest = %s, %s mm) | title '%s', rows %s, zones %s | pulled %.2f -> %.2f | the joint went %s mm | picture's middle changed %.1f %%" % (
        name, part.get("joint"), "bind" if part.get("bind") else "first look", [round(x * 1000, 1) for x in rest], moves[0]["title"], [x["row"] for x in moves], zones,
        (s0.get("part") or {}).get("p", -1), (s1.get("part") or {}).get("p", -1), went, changed(a, b)))

if __name__ == "__main__":
    want = [x.lower() for x in sys.argv[1:]]
    m = evp.load(evp.MAP, {})
    if "yaw" not in m: m = evp.room_map()
    for name, item, number in GUNS:
        if want and name.lower() not in want: continue
        try: one(name, item, number, m)
        except Exception as e: print("%-8s FAILED: %r" % (name, e))
    P.home()
