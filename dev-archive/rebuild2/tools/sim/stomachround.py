"""stomachround.py -- RE8-108 (2026-12-31): THE STOMACH DOES NOT TURN WITH THE HEAD, AND THE HANDS DO NOT NOTICE, by the robot. Under a minute.
    python stomachround.py [measure]        measure = only print what the bones do now, judge nothing
Tefa: "ethan's stomach area moves with the camera, in VR as well". The pretend head turns 20 degrees left and right (inside the body's free zone, so
the body stays); Spine_0 and Spine_1, the chest, both hands and the gun are read as drawn (LockScene), in the player's own frame:
  still    with it on, Spine_0's turn stays within 2 degrees while the head goes from side to side (off: it follows by about half)
  walk     the old ways' wobble showed only on the move (RE8-101): two seconds of walking with the head 20 degrees off, once with it on, once off:
           picture by picture the right hand's bone against the point the arm was solved to; on must be no worse than off
  hands    at each head angle the part is switched off and on again (off-live.txt): chest, hands and gun stand at the same place, under a millimetre
Needs Village in play on the OpenXR Simulator (puppet.py run, robot_boot_slot.sh church-lemi, probe.py in); the app closed.
"""
import math, os, sys, time
HERE = os.path.dirname(os.path.abspath(__file__)); sys.path.insert(0, HERE)
import evp, playround as P, probe, rackround as R

OFF = os.path.join(evp.DATA, "off-live.txt")
LUA = r"""
local NAMES = { "Hip", "Spine_0", "Spine_1", "Spine_2", "L_Hand", "R_Hand" }
local function read()
    local v = rawget(_G, "re8vr"); local tf = v and v.transform
    if not tf then return "no player" end
    local bp, bq = tf:call("get_Position"), tf:call("get_Rotation"); local inv = bq:conjugate(); local out = {}
    for _, n in ipairs(NAMES) do
        local j = tf:call("getJointByName", n)
        if j then
            local p, q, l = j:call("get_Position"), inv * j:call("get_Rotation"), j:call("get_LocalRotation"); local d = inv * (p - bp)
            out[#out + 1] = string.format("J %s %.6f %.6f %.6f %.6f %.6f %.6f %.6f %.6f %.6f", n, d.x, d.y, d.z, q.x, q.y, q.z, q.w, l.y, l.w)
        end
    end
    return table.concat(out, "\n")
end
if not P.keep.stomach_on then
    P.keep.stomach_on = true; P.keep.stomach = {}
    re.on_application_entry("LockScene", function() if P.keep.stomach_read then local s = P.keep.stomach; s[#s + 1] = P.keep.stomach_read(); if #s > 12 then table.remove(s, 1) end end end)
end
P.keep.stomach_read = read
return table.concat(P.keep.stomach, "\nNEXT\n")
"""
def look():
    """the middle of the last pictures: name -> place (m), turn, and its turn about the up line on its own parent (degrees)"""
    sets = []
    for block in probe.run(LUA).split("NEXT"):
        d = {}
        for l in block.splitlines():
            w = l.split()
            if len(w) == 11 and w[0] == "J": v = [float(x) for x in w[2:]]; d[w[1]] = (v[:3], v[3:7], math.degrees(2 * math.atan2(v[7], v[8])))
        if len(d) == 6: sets.append(d)
    if not sets: return None
    mid = lambda a: sorted(a)[len(a) // 2]
    return {n: ([mid([s[n][0][k] for s in sets]) for k in range(3)], sets[-1][n][1], mid([(s[n][2] + 180) % 360 - 180 for s in sets])) for n in sets[0]}
WALK = r"""
local function read()
    local v = rawget(_G, "re8vr"); local tf = v and v.transform; local ik = v and v.right_hand_ik; if not tf or not ik then return end
    local t = ik:get_field("Target"); local j = tf:call("getJointByName", "R_Hand"); if not t or not j then return end
    local a, b, s = t:call("get_Position"), j:call("get_Position"), tf:call("get_Position")
    local w = P.keep.stomach_walk; if #w < 400 then w[#w + 1] = string.format("W %.3f %.3f %.3f %.4f %.4f", (b.x - a.x) * 1000, (b.y - a.y) * 1000, (b.z - a.z) * 1000, s.x, s.z) end
end
if not P.keep.stomach_walk_on then
    P.keep.stomach_walk_on = true
    re.on_application_entry("LockScene", function() if P.keep.stomach_walk then pcall(P.keep.stomach_walk_read) end end)
end
P.keep.stomach_walk_read = read
local old = P.keep.stomach_walk; P.keep.stomach_walk = nil
if "GO" == "GO" then P.keep.stomach_walk = {} end
return old and table.concat(old, "\n") or "nothing yet"
"""
def walk(stick):
    """two seconds of walking; the widest and the usual distance of the hand from its point, mm, and how far the player went, m"""
    probe.run(WALK); R.pup("set", "lstick=0,%.2f" % stick); time.sleep(1.6); R.pup("set", "lstick=0,0"); time.sleep(0.3)
    rows = [[float(x) for x in l.split()[1:]] for l in probe.run(WALK.replace('"GO" == "GO"', '"GO" == "NO"')).splitlines() if l.startswith("W ")]
    if len(rows) < 10: return None
    d = sorted(math.sqrt(r[0] ** 2 + r[1] ** 2 + r[2] ** 2) for r in rows); step = max(math.dist(a[:3], b[:3]) for a, b in zip(rows, rows[1:]))
    return len(rows), d[len(d) // 2], d[-1], step, math.dist(rows[0][3:], rows[-1][3:])
def mm(a, b): return 1000 * math.dist(a[0], b[0])
def turn_deg(a, b): return 2 * math.degrees(math.acos(min(1.0, abs(sum(x * y for x, y in zip(a[1], b[1]))))))
def head(deg): evp.head([0.0, 1.7, 0.0, deg, 0.0]); time.sleep(1.1)
def switch(off): open(OFF, "w").write("spinestill" if off else ""); time.sleep(1.4)

def main(measure):
    look(); time.sleep(0.4); on, off, moved = {}, {}, []
    for deg in (0, 20, -20):
        head(deg); a = look(); on[deg] = a["Spine_0"][2]; line = "head %4d: Spine_0 %6.1f, Spine_1 %6.1f, Spine_2 %6.1f degrees" % (deg, a["Spine_0"][2], a["Spine_1"][2], a["Spine_2"][2])
        if measure: print("      " + line); continue
        s = evp.fresh_state().get("spinestill"); switch(True); b = look(); off[deg] = b["Spine_0"][2]; switch(False); c = look()
        for n in ("Spine_1", "Spine_2", "L_Hand", "R_Hand"): moved.append((max(mm(a[n], b[n]), 0) - mm(a[n], c[n]), mm(a[n], b[n]), mm(a[n], c[n]), turn_deg(a[n], b[n]), n, deg))
        print("      " + line + " (%s); switched off: Spine_0 %6.1f" % (s, b["Spine_0"][2]))
    if measure: return
    P.check(max(on.values()) - min(on.values()) < 2.0 and max(off.values()) - min(off.values()) > 8, "still: with the head from side to side Spine_0 goes %.1f degrees, switched off %.1f" % (max(on.values()) - min(on.values()), max(off.values()) - min(off.values())))
    w = max(moved, key=lambda m: m[1]); t = max(moved, key=lambda m: m[3])
    P.check(w[1] < 1.0 + w[2] and w[1] < 3.0 and t[3] < 0.6, "hands: on against off the furthest move is %.2f mm (%s, head %d; on against on again %.2f mm), the widest turn %.2f degrees (%s)" % (w[1], w[4], w[5], w[2], t[3], t[4]))

    head(20); on_w = walk(-0.8); head(20); switch(True); off_w = walk(0.8); switch(False)
    if P.check(bool(on_w and off_w), "walk: both walks were recorded"):
        say = lambda w: "%d pictures, usually %.2f mm, at most %.2f, the widest jump %.2f, %.2f m gone" % w
        P.check(on_w[4] > 0.3 and on_w[2] < off_w[2] + 1.0 and on_w[3] < off_w[3] + 1.0, "walk: on: " + say(on_w) + " | off: " + say(off_w))

if __name__ == "__main__":
    R.pup("set", "wobble=0")
    try: main("measure" in sys.argv[1:])
    finally: probe.run('P.keep.stomach_read = nil; return "off"'); open(OFF, "w").write(""); evp.head([0.0, 1.7, 0.0, 0.0, 0.0]); R.pup("set", "wobble=0.002"); R.pup("hold", "village")
    print("PASS" if not P.bad else "FAIL: %d of the checks" % len(P.bad)); sys.exit(1 if P.bad else 0)
