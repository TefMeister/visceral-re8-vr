"""spreadround.py -- RE8-170 (2026-12-31): FINGERS PUSHED FROM THE SIDE PART, by the robot. About a minute.
    python spreadround.py [picture folder]
Tefa: "i think fingers also need to separate, not just curl". Both hands empty; the right hand points straight ahead behind the left one, whose
fingers hang down, and its index finger is pushed in between the left index and middle finger:
  rest     apart: no finger is spread
  part     pushed in: the left index goes one way, the middle finger the other, and the drawn bones really stand further apart
  calm     held there, picture by picture (the mod's own finger record): never more than 3 degrees a picture, never a degree one way and a
           degree back (the twitch Tefa saw on b246), none past its limit. They do follow the empty hands' slow sway, that is not a fault
  back     taken out: everything is at nothing again and the drawn bones are where they were
  off      the switch fingerspread: pushed in again, no spread (the same push, so it is the spread that does it)
Needs Village in play on the OpenXR Simulator (puppet.py run, robot_boot_slot.sh church-lemi, probe.py in) and evp.py run; the app closed.
"""
import math, os, sys, time
HERE = os.path.dirname(os.path.abspath(__file__)); sys.path.insert(0, HERE)
import evp, playround as P, probe, rackround as R, secondgun as G

LUA = open(os.path.join(HERE, "q_hand_joints.lua"), encoding="utf-8").read()
OFF = os.path.join(evp.DATA, "off-live.txt")
# measured 2026-12-31 (index bone / index -> ring knuckle, in the room): the left hand at yaw 90 hangs down with its knuckles side by side, the right
# one at pitch 90 points straight ahead on its edge: its fingers, one above the other, all go into the one upright gap
LEFT, RIGHT_TURN = [-0.05, 1.42, -0.42, 90, 0], [0, 90]
def joints():
    out = {}
    if "not yet" in probe.run(LUA): time.sleep(0.3)
    for l in probe.run(LUA).splitlines():
        w = l.split()
        if len(w) == 12: out[(w[0], w[1], int(w[2]))] = [float(x) for x in w[3:6]]
    return out
def sub(a, b): return [x - y for x, y in zip(a, b)]
def mid(a, b): return [(x + y) / 2 for x, y in zip(a, b)]
def between(j):
    """millimetres between the left index and middle finger's last bones, along the line of the knuckles: a bend does not change it"""
    k = sub(j[("L", "Ring", 1)], j[("L", "Index", 1)]); n = math.sqrt(sum(x * x for x in k)); d = sub(j[("L", "Middle", 3)], j[("L", "Index", 3)])
    return 1000 * sum(x * y for x, y in zip(k, d)) / n
def held_record(t0, t1):
    """the mod's own record of every picture between two of its times: the widest step of a finger's spread, how often one swung back"""
    rows = [l.split(",") for l in open(os.path.join(evp.DATA, "fingertrace.csv")) if l.strip()]; head = [w.strip() for w in rows[0]]
    cols = [i for i, w in enumerate(head) if w.endswith("_spread")]; worst = swings = 0; was = last = None; n = 0
    for q in rows[1:]:
        if len(q) != len(head) or not t0 <= float(q[0]) <= t1: continue
        v = [float(q[i]) for i in cols]; n += 1
        if was:
            d = [a - b for a, b in zip(v, was)]; worst = max(worst, max(map(abs, d)))
            if last: swings += sum(1 for a, b in zip(d, last) if a * b < 0 and min(abs(a), abs(b)) > 1)
            last = d
        was = v
    return n, worst, swings
def spreads(): s = evp.fresh_state(); return s.get("l_spread"), s.get("r_spread"), s.get("fingers") or {}
def right(at): R.pup("set", "right=%.4f,%.4f,%.4f,%d,%d" % (*at, *RIGHT_TURN))
def slide(a, b, secs, n=12):
    for i in range(1, n + 1): right([a[k] + (b[k] - a[k]) * i / n for k in range(3)]); time.sleep(secs / n)

WALL = os.path.join(evp.DATA, "wall.txt")
def picture(folder, name, j, m):
    """the left hand's fingers from straight ahead of the back of the hand, 20 cm away (the fly camera)"""
    if not folder: return
    import gunview
    c = mid(j[("L", "Index", 2)], j[("L", "Middle", 2)]); o = evp.to_room(m, c); k, s = math.cos(m["yaw"]), math.sin(m["yaw"])
    world = lambda r: [m["origin"][0] + k * r[0] - s * r[2], m["origin"][1] + r[1], m["origin"][2] + s * r[0] + k * r[2]]
    x = evp.load(); x["fly"] = 1; evp.save(x); time.sleep(0.8); gunview.look(c, world([o[0], o[1] + 0.05, o[2] - 0.26]), m); time.sleep(0.5)
    G.picture(folder, name); evp.head([0.0, 1.7, 0.0, 0.0, 0.0]); time.sleep(0.4); x = evp.load(); x["fly"] = 0; evp.save(x); time.sleep(0.4)

def main(folder):
    if evp.fresh_state().get("gun"): P.grip_at(P.spots()[0])
    if not P.check(not evp.fresh_state().get("gun"), "both hands are empty"): return
    m = evp.load(evp.MAP, {}) or evp.room_map(); R.pup("set", "wobble=0.0003", "left=" + ",".join(map(str, LEFT)))
    at = [LEFT[0], LEFT[1], LEFT[2] + 0.45]; right(at); time.sleep(1.6)
    j = joints(); l0, r0, _ = spreads(); wide0 = between(j)
    P.check(max(map(abs, l0 + r0)) < 0.1, "rest: apart, spreads %s %s, the left index and middle finger %.1f mm apart" % (l0, r0, wide0))
    # where the right index tip has to go: between the two fingers' middle bones, a little past them
    room = lambda w: evp.to_room(m, w)
    goal = mid(room(mid(j[("L", "Index", 2)], j[("L", "Index", 3)])), room(mid(j[("L", "Middle", 2)], j[("L", "Middle", 3)])))
    tip = room(j[("R", "Index", 3)]); need = sub(goal, tip); need[2] -= 0.03
    near = [at[0] + need[0], at[1] + need[1], at[2] + need[2] + 0.10]; end = [near[0], near[1], near[2] - 0.10]
    print("      the right index finger has %s cm to go" % [round(x * 100, 1) for x in need])
    slide(at, near, 0.8); time.sleep(0.3); slide(near, end, 1.5); time.sleep(1.0); t0 = evp.fresh_state()["t"]
    j1 = joints(); wide1 = between(j1); reads = []
    for _ in range(6): reads.append(spreads()); time.sleep(0.2)
    picture(folder, "in", j1, m); l, r, f = reads[-1]
    # how the opening is shared between the two fingers hangs on where the slow sway has them (-9.2 / +3.9 one run, -1.5 / +1.2 another): what counts is
    # that each goes its own way, that the drawn bones stand apart, and that nothing is inside anything (the gaps: finger to finger, mm)
    gap = min((f.get("l_mm") or [-99])[:2] + (f.get("r_mm") or [-99])[:1])
    P.check(l[0] * l[1] < 0 and abs(l[0]) + abs(l[1]) > 2 and wide1 - wide0 > 4 and gap > -1.0, "part: left %s, right %s; the left index and middle finger %.1f -> %.1f mm apart; gaps left %s right %s mm" % (l, r, wide0, wide1, f.get("l_mm"), f.get("r_mm")))
    n, step, swings = held_record(t0, evp.fresh_state()["t"])
    P.check(n > 20 and step <= 3.05 and swings == 0 and max(map(abs, l + r)) <= 15.05, "calm: %d pictures, the widest step %.2f degrees, swung back %d times" % (n, step, swings))
    slide(end, near, 0.8); slide(near, at, 0.5); time.sleep(1.2); l, r, _ = spreads(); wide2 = between(joints())
    P.check(max(map(abs, l + r)) < 0.1 and abs(wide2 - wide0) < 1.0, "back: spreads %s %s, %.1f mm apart" % (l, r, wide2))
    open(OFF, "w").write("fingerspread"); time.sleep(1.4)
    try:
        slide(at, near, 0.5); slide(near, end, 1.0); time.sleep(0.8); l, r, _ = spreads(); j3 = joints(); wide3 = between(j3); picture(folder, "off", j3, m)
        P.check(max(map(abs, l + r)) < 0.1 and wide3 < wide1 - 4, "off: the same push with the part switched off: spreads %s, %.1f mm apart" % (l, wide3))
        slide(end, near, 0.4)
    finally: open(OFF, "w").write(""); time.sleep(0.2)

if __name__ == "__main__":
    wall = open(WALL).read(); open(WALL, "w").write(" ".join(wall.split()[:4] + ["0"]))      # the wall's own balls hidden for the pictures
    try: main(sys.argv[1] if len(sys.argv) > 1 else None)
    finally: open(WALL, "w").write(wall); R.pup("set", "wobble=0.002"); R.pup("hold", "village")
    print("PASS" if not P.bad else "FAIL: %d of the checks" % len(P.bad)); sys.exit(1 if P.bad else 0)
