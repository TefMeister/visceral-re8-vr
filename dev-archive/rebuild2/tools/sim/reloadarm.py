"""reloadarm.py -- RE8-268 / F-592 (2026-12-25): WHERE THE LEFT ARM GOES WHILE A SHOTGUN RELOADS BY ITSELF. By the robot's hands.
The M1897 is fired once and reloaded by a tap of B, the left controller held out to the side: first with the cure switched off (the
robot's word "reloadarm:0", puppet.cpp), then with it on. All the while the game says "reloading" a probe reads the left hand's target:
its height above the feet, its way from the right hand and from the left hand as drawn.
  EXPECTED off: the target far from the gun (measured 2026-12-25: 1.47 m), the hand far from it (1.34 m).   on: the target beside the gun, the hand on it.
    python reloadarm.py [picture folder]          (about 40 s)
Needs Village in play on the OpenXR Simulator, probe.py in before the start, puppet.py run, evp.py run; the app closed.
"""
import atexit, json, os, sys, time
HERE = os.path.dirname(os.path.abspath(__file__)); sys.path.insert(0, HERE)
import caseround as C, evp, maground as M, probe, rackround as R

SET = """
P.arm = {n=0, up=0, apart=0, gun=0, worst=0}
if not P.arm_on then P.arm_on = true
  re.on_application_entry("PrepareRendering", function()
    local r = P.arm
    if not r or not re8vr.is_reloading or not re8vr.left_hand_ik or not re8vr.transform then return end
    local t = re8vr.left_hand_ik:get_field("Target"):call("get_Position")
    local h = re8vr.transform:call("getJointByName", "L_Hand"):call("get_Position")
    local g = re8vr.transform:call("getJointByName", "R_Hand"):call("get_Position")
    local a = (t - h):length()
    r.n = r.n + 1; r.up = r.up + t.y - re8vr.transform:call("get_Position").y; r.apart = r.apart + a; r.gun = r.gun + (t - g):length()
    if a > r.worst then r.worst = a end
  end)
end
return "set"
"""
GET = "local r = P.arm; local n = math.max(r.n, 1); return string.format('%d %.3f %.3f %.3f %.3f', r.n, r.up / n, r.apart / n, r.gun / n, r.worst)"


def tell(text): M.say(cmd=text, cmd_seq=int(evp.load().get("cmd_seq", 0)) + 1, puppet=0, lg=0, zone="", pose=None); time.sleep(0.6)
def loaded(): return (evp.fresh_state(0.3).get("shells") or {}).get("loaded")


def one(follow, folder, m):
    if (evp.fresh_state().get("rack") or {}).get("pump"):          # a gun just given, or just fired, owes a pump: it holds its shot back until then
        pump = C.Pump(m, evp.fresh_state()["partmoves"][0]["row"]); pump.dock(); pump.back(); pump.forward(); pump.off()
    R.glide([-0.45, 1.20, -0.25], 0.6)
    tell("reloadarm:%d" % follow)
    before = loaded(); R.pup("tap", "rt", "0.2"); time.sleep(1.2); fired = loaded()
    print("   cure %s: %s in the gun, a shot: %s" % ("ON" if follow else "off", before, fired), flush=True)
    said = probe.run(SET)
    if "set" not in said: sys.exit("the probe did not answer: " + said[:200])
    R.pup("tap", "b", "0.12"); shot = None
    end = time.time() + 7.0; seen = 0
    while time.time() < end:
        time.sleep(0.8)
        if folder and shot is None:
            import gameshot; shot = os.path.join(folder, "reload-cure-%s.png" % ("on" if follow else "off")); gameshot.grab()[0].save(shot)
        v = probe.run(GET).split()[-5:]; n = int(v[0])
        if n and n == seen: break          # the reload is over
        seen = n
    up, apart, gun, worst = (float(x) for x in v[1:])
    print("   %d pictures of the reload: the target %.2f m above the feet, %.2f m from the right hand; the left hand %.2f m from it (worst %.2f); now %s in the gun" %
          (n, up, gun, apart, worst, loaded()), flush=True)
    return n, up, apart, gun


if __name__ == "__main__":
    folder = sys.argv[1] if len(sys.argv) > 1 else None
    if folder: os.makedirs(folder, exist_ok=True)
    atexit.register(M.put_learned_back, M.keep_learned()); atexit.register(tell, "reloadarm:1")
    tell("gun:2838037082"); R.pup("hold", "village"); time.sleep(5)
    if evp.fresh_state().get("gun") != 3036: sys.exit("NOT RUN: the M1897 is not in the hand")
    if not loaded(): R.pup("tap", "rt", "0.3"); time.sleep(9)
    m = R.hand_map(); R.pup("hold", "village"); time.sleep(1.5)
    off, on = one(0, folder, m), one(1, folder, m); R.pup("hold", "village")
    if not off[0] or not on[0]: print("NOT RUN: the game did not reload (%d and %d pictures)" % (off[0], on[0])); sys.exit(1)
    cause, cure = off[2] > 1.0 and off[3] > 1.0, on[2] < 0.10 and on[3] < 0.9
    print("the cause: %s    the cure: %s" % ("as read (the arm aims far below the gun)" if cause else "NOT as read", "works" if cure else "DOES NOT WORK"))
    print("PASS" if cause and cure else "FAIL")
