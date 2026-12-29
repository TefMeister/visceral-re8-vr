"""slowpull.py [guns...] -- RE8-353 / F-766 (2026-12-29): THE MAGAZINE PULLED OUT SLOWLY MUST STAY OUT.
The left hand docks at the magazine, lets it out and goes down 1 cm at a time to 32 cm, about 4 cm a second, as a careful person does. Printed:
where the magazine is from the well's middle at every change of state. PASS = it comes into the hand, never goes home by itself on the way
down, and does go home when the hand brings it back up. (maground.py's coarse steps can jump over the place where it hopped back.)
    python slowpull.py            the ten magazine guns          python slowpull.py LEMI F2
    python slowpull.py worn LEMI  the same by the pretend CONTROLLER, as in a headset (without it the hand is the app's own: Enhanced VR Presence, HAND ON)
Needs Village in play on the OpenXR Simulator (puppet.py run, robot_boot_slot.sh) and evp.py run."""
import os, sys, time
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import evp, maground as M
NAMES = "seated,on the hand,in the hand,falling,none,going in,on its path,finishing".split(",")
def one(name, item, short):
    d = evp.load(); M.SEQ[0] = max(M.SEQ[0], int(d.get("cmd_seq", 0))) + 1
    M.say(cmd="gun:%d" % item, cmd_seq=M.SEQ[0], puppet=0, lg=0, zone="", pose=None)
    end = time.time() + 8
    while time.time() < end and M.st("gun")["gun"] != short: pass
    M.say(puppet=1, lg=1, zone="mag", move="", pose=None); time.sleep(1.6)
    s = M.st("dock", "mag", "ltarget_gun"); t0 = s["ltarget_gun"]
    if not t0: return "no place at the magazine", False
    if s["mag"] % 10 != 0: M.say(puppet=0, lg=0); return "starts with no magazine in (state %s)" % s["mag"], False
    if s["dock"]: M.say(zone="", pose=M.pose_at(t0)); time.sleep(0.6)
    else: M.say(lg=0); time.sleep(0.5); M.say(zone="", pose=M.pose_at(t0)); time.sleep(0.8); M.say(lg=1); time.sleep(1.2)
    M.release(name); time.sleep(0.3); seen, last, bad = [], None, False
    def look(cm):
        nonlocal last, bad
        s = evp.state(); m = (s.get("mag") or 0) % 10; w = s.get("well_dist")
        if m != last: seen.append("%s at %+d cm%s" % (NAMES[m], cm, "" if w is None or w < 0 else " (%.1f cm from the well)" % (w * 100))); last = m
        return m
    for cm in range(0, 33):                               # past the widest wells (a pistol's: "brought back" counts from about 25 cm on)
        M.say(pose=M.pose_at(t0, -cm / 100.0)); end = time.time() + 0.25
        while time.time() < end: bad |= look(-cm) in (5, 6, 7); time.sleep(0.02)
    out = last == 2
    for cm in range(32, -1, -2):
        M.say(pose=M.pose_at(t0, -cm / 100.0)); end = time.time() + 0.2
        while time.time() < end: look(-cm); time.sleep(0.02)
    time.sleep(1.2); home = look(0) == 0; M.say(lg=0, pose=None, puppet=0); time.sleep(0.8)
    return "; ".join(seen), out and home and not bad
def worn(name, item, short):
    import playround as P, rackround as R
    P.gun(item); m = R.hand_map(); R.pup("hold", "village"); time.sleep(1.0)
    if (evp.fresh_state().get("mag") or 0) % 10 != 0: return "starts with no magazine in", False
    ok, hand = P.dock_mag(m)
    if not ok: R.pup("set", "lg=0"); return "did not dock at the magazine", False
    R.pup("tap", *(("b", "0.12") if name in M.PISTOLS else ("lt", "0.25"))); time.sleep(0.4); seen, last, bad = [], None, False
    def look(cm):
        nonlocal last, bad
        k = (evp.state().get("mag") or 0) % 10
        if k != last: seen.append("%s at %+d cm" % (NAMES[k], cm)); last = k
        return k
    look(0)
    for cm in range(1, 33):
        hand[1] -= 0.01; R.pup("glide", "left", "%.4f,%.4f,%.4f" % tuple(hand), "0.2"); end = time.time() + 0.25
        while time.time() < end: bad |= look(-cm) in (3, 4, 5, 6, 7) or (cm > 14 and last == 0); time.sleep(0.02)
    out = last == 2; P.into_well(m); time.sleep(1.0); home = look(0) == 0
    R.pup("set", "lg=0"); R.pup("hold", "village"); time.sleep(0.8)
    return "; ".join(seen), out and home and not bad
if __name__ == "__main__":
    args = sys.argv[1:]; by_hand = "worn" in args; want = [a.lower() for a in args if a != "worn"]; kept = M.keep_learned(); n = f = 0
    try:
        for g in M.GUNS:
            if want and g[0].lower() not in want: continue
            text, ok = (worn if by_hand else one)(*g); n += 1; f += not ok; print("%-8s %s  %s" % (g[0], "PASS" if ok else "FAIL", text), flush=True)
    finally: M.put_learned_back(kept)
    print("SLOWPULL %s (%d of %d)" % ("FAIL" if f else "PASS", n - f, n)); sys.exit(1 if f else 0)
