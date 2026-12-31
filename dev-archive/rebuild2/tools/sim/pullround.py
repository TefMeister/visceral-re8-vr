"""pullround.py -- RE8-210 (2026-12-31): THE GUN'S TRIGGER FOLLOWS THE FINGER, by the robot. Under a minute.
    python pullround.py [picture folder]
Tefa: "for the finger to start curling without any dead zone with the right trigger button, and half way through pressing it down it fires
the gun, then pressing the right trigger to the end also presses the gun trigger to the end in game". The LEMI with 6 rounds in the right hand:
  hooked   our functions sit in the headset's table, ours was handed over with the buttons, the headset answers with an amount
  follows  0, 0.1, 0.25, 0.4, 0.48: the gun's trigger stands exactly that far, no shot
  fires    0.55: one shot (the headset layer itself says "pressed" from 0.75 on only, so the half way is ours)
  to end   1.0: the trigger all the way, no second shot
  let go   0.45: still held; 0.3: let go; 0.6: the second shot
  joint    the gun's own Trigger joint, asked of the game: its turn grows with the pull
  left     LT the same way: the amount is there, the right trigger's is not touched
Needs Village in play on the OpenXR Simulator (puppet.py run, robot_boot_slot.sh church-lemi, probe.py in) and evp.py run.
"""
import math, os, sys, time
HERE = os.path.dirname(os.path.abspath(__file__)); sys.path.insert(0, HERE)
import evp, playround as P, probe, rackround as R, secondgun as G

JOINT = r"""
local function read()
    local v = rawget(_G, "re8vr"); local player = v and v.player
    if not player then return "no player" end
    for _, t in ipairs({ "app.PlayerUpdaterFPS", "app.PlayerUpdater" }) do
        local ty = sdk.typeof(t); local ok, up = pcall(function() return ty and player:call("getComponent(System.Type)", ty) end)   -- no such type here = nil: asked every frame it was 40 errors a second in the log
        local pg = ok and up and up:call("get_playerGun"); local w = pg and pg:call("get_equipWeaponObject")
        local go = w and (w:get_field("<owner>k__BackingField") or w:call("get_GameObject"))
        local j = go and go:call("get_Transform"):call("getJointByName", "Trigger")
        if j then local q = j:call("get_LocalRotation"); return string.format("TURN %.5f %.5f %.5f %.5f", q.x, q.y, q.z, q.w) end
    end
    return "no trigger joint"
end
if not P.keep.trigger_joint_on then      -- at LockScene, after every write of ours (the probe runs at UpdateMotion: the game's own pose)
    P.keep.trigger_joint_on = true
    re.on_application_entry("LockScene", function() if P.keep.trigger_joint_read then P.keep.trigger_joint = P.keep.trigger_joint_read() end end)
end
P.keep.trigger_joint_read = read
return P.keep.trigger_joint or "not yet"
"""
def joint_turn():
    """the Trigger joint's own turn on the gun as drawn, as a quaternion"""
    for _ in range(3):
        for l in probe.run(JOINT).splitlines():
            if l.startswith("TURN"): return [float(x) for x in l.split()[1:]]
        time.sleep(0.2)
def angle(a, b): return 2 * math.degrees(math.acos(min(1.0, abs(sum(x * y for x, y in zip(a, b))))))
def rt(v, button="rt"):
    R.pup("set", "%s=%.2f" % (button, v)); time.sleep(0.45); s = evp.fresh_state(0.3)
    return s.get("trigger") or {}, s.get("pull") or {}, int(G.guns()["LEMI"]["rounds"])

def main(folder):
    if not P.gun(G.LEMI, 3.0): return
    R.load(0); print("      the LEMI loaded: " + R.load(6))
    t, p, n0 = rt(0.0)
    if not P.check(p.get("in") and p.get("live") == [True, True] and t.get("real") and n0 == 6, "hooked: %s, rounds %d" % (p, n0)): return
    rows = [(v,) + rt(v) for v in (0.1, 0.25, 0.4, 0.48)]
    P.check(all(abs(r[1]["k"] - r[0]) < 0.03 for r in rows) and all(not r[2]["down"][1] and r[3] == 6 for r in rows), "follows: " + ", ".join("%.2f -> %.2f" % (r[0], r[1]["k"]) for r in rows) + ", rounds %d" % rows[-1][3])
    t, p, n = rt(0.55); P.check(p["down"][1] and n == 5 and abs(t["k"] - 0.55) < 0.03, "fires: 0.55: rounds 6 -> %d, the trigger at %.2f" % (n, t["k"]))
    G.picture(folder, "half")
    t, p, n = rt(1.0); P.check(n == 5 and t["k"] > 0.98, "to end: 1.0: the trigger at %.2f, %.1f degrees, rounds %d" % (t["k"], t.get("deg", 0), n)); G.picture(folder, "full"); j1 = joint_turn()
    t, p, a = rt(0.45); u, q, b = rt(0.3); w, e, c = rt(0.6)
    P.check(p["down"][1] and a == 5 and not q["down"][1] and b == 5 and e["down"][1] and c == 4, "let go: 0.45 held: %s, 0.30 held: %s, 0.60: rounds %d -> %d" % (p["down"][1], q["down"][1], b, c)); j2 = joint_turn()
    rt(0.25); j3 = joint_turn(); rt(0.0); j0 = joint_turn(); G.picture(folder, "none")
    turns = [angle(j0, j) for j in (j3, j2, j1)] if all((j0, j1, j2, j3)) else []
    P.check(len(turns) == 3 and 2 < turns[0] < turns[1] < turns[2], "joint: the gun's trigger turned %s degrees at 0.25, 0.60 and 1.00" % " / ".join("%.1f" % x for x in turns))
    t, p, n = rt(0.3, "lt"); P.check(abs(p["at"][0] - 0.3) < 0.03 and p["at"][1] < 0.02 and t["k"] < 0.02, "left: LT at 0.30: heard %.2f left, %.2f right, the right gun's trigger at %.2f" % (p["at"][0], p["at"][1], t["k"]))

if __name__ == "__main__":
    try: main(sys.argv[1] if len(sys.argv) > 1 else None)
    finally: R.pup("set", "lt=0", "rt=0"); R.pup("hold", "village"); probe.run('P.keep.trigger_joint_read = nil; return "off"')   # 2026-12-31: the reader went on after the check
    print("PASS" if not P.bad else "FAIL: %d of the checks" % len(P.bad)); sys.exit(1 if P.bad else 0)
