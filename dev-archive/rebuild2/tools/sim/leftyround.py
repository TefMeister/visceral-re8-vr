"""leftyround.py -- RE8-274 (2026-12-31): THE LEFT-HANDED PROFILE, by the robot. About a minute and a half.
    python leftyround.py [picture folder] [empty] [LEMI|M1911|SYG-12|...]     empty = no round in the gun: the rack is due
handed.txt says "left" for the run (what it said before is put back at the end):
  hung     the gun in hand sits on the LEFT hand, as far from its wrist as it sat from the right one; the mod works on it as a gun in the left hand
  fingers  the left hand's fingers stand as the right one's did round the grip, mirrored
  fires    LT: one round, RT: none; the gun kicks
  eject    B: the magazine is out (a long gun: RG on the magazine and RT, then let go)
  pouch    RG at the RIGHT hip: a magazine in the right hand
  in       brought to the well: seated
  rack     (when due) RG and RT on the slide, pulled back, let go
  holster  LG at the left shoulder (the right-handed right shoulder, mirrored) puts the gun away and draws it again; it hangs left again
  right    handed.txt says "right": the gun is on the right hand again, RT fires, LT does not
Needs Village in play on the OpenXR Simulator (puppet.py run, robot_boot_slot.sh church-lemi, probe.py in) and evp.py run; the app closed.
"""
import atexit, math, os, sys, time
HERE = os.path.dirname(os.path.abspath(__file__)); sys.path.insert(0, HERE)
import evp, maground as M, playround as P, probe, rackround as R, secondgun as G, sparework as W

FILE = os.path.join(evp.DATA, "handed.txt")
ARGS = sys.argv[1:]; EMPTY = "empty" in ARGS; NAMES = {g[0]: g[1] for g in M.GUNS}
GUN = next((a for a in ARGS if a in NAMES), "LEMI"); FOLDER = next((a for a in ARGS if a != "empty" and a not in NAMES), None)
LONG = ("SYG-12", "WCX", "Dragoon")
ONE = 3 if GUN == "Dragoon" else 1      # rounds for one short tap: the Dragoon fires on by itself (2 in 0.12 s, in either hand)
AWAY, POUCH = [0.32, 1.25, -0.30], [0.20, 1.08, -0.02]
LUA = r"""
local function read()
    local v = rawget(_G, "re8vr"); local tf = v and v.transform; if not tf then return "no player" end
    local out = {}
    for _, h in ipairs({ "L", "R" }) do
        for _, f in ipairs({ "IndexF1", "IndexF2", "IndexF3", "MiddleF1", "MiddleF2", "MiddleF3", "RingF1", "RingF2", "RingF3", "PinkyF1", "PinkyF2", "PinkyF3", "Thumb1", "Thumb2", "Thumb3" }) do
            local j = tf:call("getJointByName", h .. "_" .. f)
            if j then local q = j:call("get_LocalRotation"); out[#out + 1] = string.format("F %s %s %.6f %.6f %.6f %.6f", h, f, q.x, q.y, q.z, q.w) end
        end
    end
    return table.concat(out, "\n")
end
if not P.keep.fingers_on then
    P.keep.fingers_on = true
    re.on_application_entry("LockScene", function() if P.keep.fingers_read then P.keep.fingers = P.keep.fingers_read() end end)
end
P.keep.fingers_read = read
return P.keep.fingers or "not yet"
"""
def fingers():
    probe.run(LUA); time.sleep(0.3); d = {}
    for l in probe.run(LUA).splitlines():
        w = l.split()
        if len(w) == 7 and w[0] == "F": d[(w[1], w[2])] = [float(x) for x in w[3:]]
    return d
def off_deg(a, b): return 2 * math.degrees(math.acos(min(1.0, abs(sum(x * y for x, y in zip(a, b))))))
def say(word):
    with open(FILE, "w") as f: f.write(word + "\n")
def handed(): return evp.fresh_state(0.3).get("handed") or {}
def wait_hung(want, secs=8.0):
    end = time.time() + secs
    while time.time() < end and bool(handed().get("hung")) != want: time.sleep(0.25)
    time.sleep(0.6); return handed()
def rounds(): return int(float(G.guns()[GUN]["rounds"])) if GUN in G.guns() else probe_rounds()
def probe_rounds():
    r = probe.run('local v = rawget(_G, "re8vr"); local w = v and v.weapon; return "ROUNDS " .. tostring(w and w:call("get_work"):call("get_includeStackSize"))')
    return int(float(r.split("ROUNDS ")[1].split()[0]))
def pull(which, secs=0.12): R.pup("tap", which, str(secs)); time.sleep(0.9)
def left_at(spot):
    n0 = P.log_len(); R.pup("glide", "left", "%.3f,%.3f,%.3f" % tuple(spot), "0.6"); time.sleep(0.95); R.pup("tap", "lg", "0.15"); time.sleep(0.6); G.mirrored_hold(); time.sleep(0.8)
    return evp.fresh_state(), P.log_since(n0, "holsters: RG", "gunpick:")
def away(s, hand): return evp.dist(s["gun_w"], s[hand]) * 100

def main():
    if G.spare().get("out"): G.press()
    if not P.gun(NAMES[GUN], 5.0): return
    print("      the %s loaded: %s" % (GUN, R.load(0 if EMPTY else 4))); time.sleep(1.2)
    s = evp.fresh_state(); d_right, grip = away(s, "rhand_w"), fingers()
    say("left"); h = wait_hung(True); G.mirrored_hold(); W.right(AWAY); time.sleep(0.5); s = evp.fresh_state(); d_left = away(s, "lhand_w")
    if not P.check(h.get("hung") is True and abs(d_left - d_right) < 1.0 and s.get("gun") == next(g[2] for g in M.GUNS if g[0] == GUN), "hung: %s, %.1f cm from the left wrist (it was %.1f from the right one), the mod's gun '%s'" % (h, d_left, d_right, s.get("gunname"))): return
    now = fingers(); G.picture(FOLDER, "hung"); mirror = lambda q: [q[0], -q[1], -q[2], q[3]]
    worst = max((off_deg(now[("L", f)], mirror(grip[("R", f)])), f) for h_, f in grip if h_ == "R")
    P.check(worst[0] < 12, "fingers: the left hand's stand as the right one's did, mirrored; the furthest %.1f degrees (%s)" % worst)
    if not EMPTY:
        a = rounds(); n0 = P.log_len(); pull("lt"); b = rounds(); time.sleep(0.6); pull("rt"); c = rounds()
        P.check(1 <= a - b <= ONE and c == b, "fires: LT %d -> %d, then RT %d -> %d | %s" % (a, b, b, c, " / ".join(l[:90] for l in P.log_since(n0, "kick:")[:2])))
    m = R.hand_map(); G.mirrored_hold(); W.right(AWAY)
    if GUN in LONG:      # magrelease.h: a long gun's: the working hand on the magazine, its own trigger; then the hand away and open: it falls
        n0 = P.log_len(); _, off = W.steer(m, "mag", 0.4); R.pup("set", "rg=1"); time.sleep(0.8); on = evp.fresh_state().get("dock"); pull("rt"); st = W.mag_state()
        P.check(st not in (0, 3), "release: the right hand on the magazine (%.1f cm, docked %s) and RT: the magazine's state %d | %s" % (off, on, st, " / ".join(l[:110] for l in P.log_since(n0, "reload:")[:3])))
        W.right(AWAY); R.pup("set", "rg=0"); time.sleep(1.6); st = W.mag_state(); P.check(st in (3, 4), "... let go away from the gun: state %d (out)" % st)
    else:
        n0 = P.log_len(); R.pup("tap", "b", "0.12"); time.sleep(1.6); st = W.mag_state(); P.check(st in (3, 4), "eject: B: the magazine's state %d | %s" % (st, " / ".join(l[:110] for l in P.log_since(n0, "reload:")[:2])))
    W.right(POUCH, 0.8); n0 = P.log_len(); R.pup("set", "rg=1"); time.sleep(1.0); s = evp.fresh_state(); G.picture(FOLDER, "magazine")
    P.check(s.get("mag") == 2, "pouch: RG at the right hip: magazine state %s (2 = in the hand) | %s" % (s.get("mag"), " / ".join(l[:110] for l in P.log_since(n0, "reload:", "holsters:")[:2])))
    _, off = W.steer(m, "well", 0.3, lambda s: s["mag_w"][:3] if s.get("mag") == 2 else None); time.sleep(1.5); s = evp.fresh_state(); due = (s.get("rack") or {}).get("due")
    P.check((s.get("mag") or 0) % 10 == 0, "in: the magazine's state %s, a rack is %s, rounds %s" % (s.get("mag"), "due" if due else "not due", rounds()))
    R.pup("set", "rg=0"); time.sleep(0.6); W.right(AWAY)
    if EMPTY: P.check(bool(due), "rack: due on the empty gun: %s" % due)
    if due:
        hand, off = W.steer(m, "part", 0.4); R.pup("set", "rg=1"); time.sleep(0.7); R.pup("set", "rt=1"); time.sleep(0.6); s = evp.fresh_state(); g = s["gun_w"]; w = W.zone(s, "part")["w"]
        back = R.qrot(g[3:7], [0, 0, -0.03]); a, b = evp.to_room(m, w), evp.to_room(m, [w[i] + back[i] for i in range(3)])
        for n in range(1, 6):
            W.right([hand[k] + n * (b[k] - a[k]) for k in range(3)], 0.4)
            if ((evp.fresh_state(0.3).get("part") or {}).get("p") or 0) >= 0.95: break
        far = (evp.fresh_state(0.3).get("part") or {}).get("p"); G.picture(FOLDER, "slide_back"); R.pup("set", "rt=0"); time.sleep(0.8); R.pup("set", "rg=0"); time.sleep(1.2); s = evp.fresh_state()
        P.check(not (s.get("rack") or {}).get("due", True), "rack: docked %s, pulled to %s, due after it: %s, rounds %s" % (s.get("dock"), far, (s.get("rack") or {}).get("due"), rounds())); W.right(AWAY)
    if GUN == "LEMI":
        x, y, z = P.spots()[W.LEMI_SPOT]; s, said = left_at([-x, y, z]); s2, said2 = left_at([-x, y, z]); h = wait_hung(True, 5.0); s2 = evp.fresh_state()
        P.check(not s.get("gun") and s2.get("gunname") == "LEMI" and h.get("hung") is True and away(s2, "lhand_w") < d_right + 1.0, "holster: LG at the left shoulder: in hand '%s', again: '%s', hung %s, %.1f cm from the left wrist | %s" % (s.get("gunname") or "", s2.get("gunname"), h.get("hung"), away(s2, "lhand_w") if s2.get("gun") else -1, " / ".join(l[:100] for l in (said + said2)[:3])))
    say("right"); h = wait_hung(False); R.pup("hold", "village"); time.sleep(1.2); s = evp.fresh_state(); a = rounds(); pull("lt"); b = rounds(); pull("rt"); c = rounds(); G.picture(FOLDER, "right_again")
    P.check(h.get("hung") is False and abs(away(s, "rhand_w") - d_right) < 1.0 and b == a and 1 <= b - c <= ONE, "right: %.1f cm from the right wrist; LT %d -> %d, RT %d -> %d" % (away(s, "rhand_w"), a, b, b, c))

if __name__ == "__main__":
    was = open(FILE).read() if os.path.exists(FILE) else None
    atexit.register(M.put_learned_back, M.keep_learned())
    try: main()
    finally:
        if was is None:
            if os.path.exists(FILE): os.remove(FILE)          # this check made it
        else: open(FILE, "w").write(was)
        R.pup("set", "lg=0", "rg=0", "rt=0", "lt=0"); R.pup("hold", "village"); probe.run('P.keep.fingers_read = nil; return "off"')
    print("PASS" if not P.bad else "FAIL: %d of the checks" % len(P.bad)); sys.exit(1 if P.bad else 0)
