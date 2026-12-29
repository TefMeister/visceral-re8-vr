"""calmround.py -- RE8-228 (2026-12-29): CALM HANDS. Read by the finger joints' own angles, in degrees:
  sway    nothing in the hands, standing still: both hands' middle joints drift, slowly, 1 to 6 degrees from end to end, the two hands not alike
  still   a gun in the right hand: the FREE left hand does not drift (under 0.5 degrees)
  shot    the LEMI fired once, then pacing: the right fingers stay on the grip, under 1 degree (one short stir of the index 3 s after a shot is the game's: skipped)
    python calmround.py [sway still shot]      under a minute
Needs Village in play on the OpenXR Simulator (puppet.py run, probe.py in, robot_boot_slot.sh church-lemi) and evp.py run; the app closed."""
import math, os, sys, time
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import evp, playround as T, probe, rackround as R, seconds as S

READ = '''local tf=sdk.get_managed_singleton("app.PropsManager"):call("get_Player"):call("get_Transform") local o={}
for _,k in ipairs({"L_IndexF2","L_MiddleF2","L_PinkyF2","R_IndexF2","R_MiddleF2","R_PinkyF2"}) do local q=tf:call("getJointByName",k):call("get_LocalRotation") o[#o+1]=string.format("%.5f,%.5f,%.5f,%.5f",q.x,q.y,q.z,q.w) end
return table.concat(o,";")'''
def read(): return [tuple(map(float, x.split(","))) for x in probe.run(READ).strip().split("\n")[-1].split(";")]
def deg(a, b): return math.degrees(2 * math.acos(min(1.0, abs(sum(x * y for x, y in zip(a, b))))))
def spread(seconds):
    """the furthest any two reads of a joint are apart, per joint"""
    got = []; t0 = time.time()
    while time.time() - t0 < seconds: got.append(read()); time.sleep(0.25)
    return [max(deg(a[j], b[j]) for a in got for b in got) for j in range(6)], len(got)
def say(v): return "left " + " ".join("%.1f" % x for x in v[:3]) + ", right " + " ".join("%.1f" % x for x in v[3:])
def fg(): return evp.fresh_state().get("fingers") or {}

if __name__ == "__main__":
    want = sys.argv[1:] or ["sway", "still", "shot"]; R.pup("set", "wobble=0"); R.pup("hold", "village")
    try:
        if "sway" in want:
            T.gun(97158149, 1.0); left = S.empty_hand(T.spots()); T.right(T.HOLD_R); time.sleep(3.0); v, n = spread(9.0)
            T.check(all(1.0 < x < 6.0 for x in v), "sway: '%s' in the hand; %s degrees in 9 s (%d reads); %s" % (left, say(v), n, fg()))
        if "still" in want:
            T.gun(97158149, 2.0); v, n = spread(6.0)
            T.check(max(v[:3]) < 0.5, "still: the LEMI in the hand; %s degrees in 6 s; %s" % (say(v), fg()))
        if "shot" in want:
            T.gun(97158149, 1.0)
            if evp.fresh_state().get("mag") == 4: R.pup("tap", "b", "0.12"); time.sleep(2.5)
            print("      loaded: " + R.load(4)); time.sleep(0.8); a = read(); R.pup("tap", "rt", "0.15"); time.sleep(4.5); worst = 0.0
            for k in range(8):
                R.pup("set", "lstick=0,%.1f" % (0.8 if k % 2 == 0 else -0.8))
                for _ in range(3): worst = max([worst] + [deg(x, y) for x, y in zip(a[3:], read()[3:])]); time.sleep(0.12)
            R.pup("set", "lstick=0,0"); T.check(worst < 1.0, "shot: the right fingers %.1f degrees off their grip at most, 5 s after a shot and pacing" % worst)
    finally: R.pup("set", "wobble=0.002", "rt=0", "lstick=0,0"); R.pup("hold", "village")
    print("CALMROUND %s (%d fail)" % ("PASS" if not T.bad else "FAIL", len(T.bad))); sys.exit(1 if T.bad else 0)
