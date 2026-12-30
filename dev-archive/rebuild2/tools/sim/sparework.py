"""sparework.py -- RE8-273 (2026-12-30): THE RIGHT HAND WORKS ON THE SPARE, by the robot. A minute and a half.
    python sparework.py [picture folder] [empty]     empty = no round in it: the rack is due
The M1911 gets 3 rounds (or none) and becomes the spare; the LEMI goes into its holster, so the right hand is empty; the spare comes out left:
  turned   the mod works on the M1911 in the left hand (state "spare": worked)
  alone    B with the right hand away from the gun: the magazine stays
  eject    RG on the gun and B: the magazine is out
  pouch    RG at the left hip: a magazine in the right hand, no weapon drawn
  in       brought to the well: it is seated, a rack is due (the gun was empty) or not (it had a round)
  rack     (when due) RG and RT on the slide, pulled back, let go: racked
  holster  RG at the right shoulder: the LEMI is drawn, the spare stays out, the mod works on the LEMI again
Needs Village in play on the OpenXR Simulator (puppet.py run, robot_boot_slot.sh church-lemi, probe.py in) and evp.py run; the app closed.
"""
import atexit, os, sys, time
HERE = os.path.dirname(os.path.abspath(__file__)); sys.path.insert(0, HERE)
import evp, maground as M, playround as P, rackround as R, secondgun as G

EMPTY = "empty" in sys.argv[1:]   # start with no round in it: the rack is due after the magazine
LEMI_SPOT = 0   # holsters.h TABLE: 0 = the right shoulder, the church save's LEMI
AWAY, POUCH = [0.30, 1.30, -0.25], [-0.20, 1.08, -0.02]

def right(room, s=0.5): R.pup("glide", "right", "%.4f,%.4f,%.4f" % tuple(room), str(s)); time.sleep(s + 0.35)
def zone(s, row): return next((z for z in s.get("zones", []) if z["id"] == row), None)
def right_palm(s):
    h = s["rhand_w"]; d = R.qrot(h[3:7], [-0.047, 0, 0]); return [h[i] + d[i] for i in range(3)]   # rackround.palm_w, mirrored
def steer(m, row, near, what=right_palm, tries=14):
    """the right hand glided until `what` (its palm, or the magazine in it) is in that zone of the spare; how far it stayed off, cm"""
    s = evp.fresh_state(0.3); z = zone(s, row)
    if z is None: return None, 99.0
    hand = evp.to_room(m, z["w"]); right(hand, 0.8); d = 9.9
    for _ in range(tries):
        s = evp.fresh_state(0.3); z = zone(s, row); at = what(s) if z else None
        if at is None: return hand, 0.0            # what was steered is not in the hand any more: it went in
        d = evp.dist(at, z["w"])
        if d < z["r"] * near: break
        a, w = evp.to_room(m, at), evp.to_room(m, z["w"]); hand = [hand[k] + 1.3 * (w[k] - a[k]) for k in range(3)]; right(hand, 0.35)
    return hand, d * 100
def mag_state(): return (evp.fresh_state(0.3).get("mag") or 0) % 10

def main(folder):
    if G.spare().get("out"): G.press()
    if not P.gun(G.M1911, 5.0): return
    print("      the M1911 loaded: " + R.load(0 if EMPTY else 3))
    print("      out of its holster: " + G.unslot(G.M1911))
    if not P.gun(G.LEMI, 3.0): return
    m = R.hand_map(); R.pup("hold", "village"); time.sleep(1.0)
    s, said = P.grip_at(P.spots()[LEMI_SPOT])
    P.check(not s.get("gun"), "the right hand is empty: in it is '%s' | %s" % (s.get("gunname") or "", " / ".join(l[:110] for l in said)))
    print("      " + G.press()); G.mirrored_hold(); right(AWAY); s = evp.fresh_state(); sp = s.get("spare") or {}
    if not P.check(sp.get("out") is True and sp.get("worked") is True and s.get("gunname") == "M1911", "turned: out %s, worked on %s, the mod's gun is '%s'" % (sp.get("out"), sp.get("worked"), s.get("gunname"))): return
    G.picture(folder, "turned")
    R.pup("tap", "b", "0.12"); time.sleep(1.0); P.check(mag_state() == 0, "alone: B away from the gun: the magazine's state %d (0 = in)" % mag_state())
    n0 = P.log_len(); _, off = steer(m, "part", 0.5); R.pup("set", "rg=1"); time.sleep(0.8); on = evp.fresh_state().get("dock"); G.picture(folder, "on_the_gun")
    R.pup("tap", "b", "0.12"); time.sleep(0.5); R.pup("set", "rg=0"); time.sleep(2.5); st = mag_state()
    P.check(on and st == 4 or st == 3, "eject: the palm %.1f cm from the slide's middle, docked on %s, the magazine's state %d | %s" % (off, on, st, " / ".join(l[:110] for l in P.log_since(n0, "reload:")[:3])))
    right(AWAY); right(POUCH, 0.8); n0 = P.log_len(); R.pup("set", "rg=1"); time.sleep(1.0); s = evp.fresh_state()
    P.check(s.get("mag") == 2 and s.get("gunname") == "M1911", "pouch: RG at the left hip: magazine state %s (2 = in the hand), the mod's gun '%s' | %s" % (s.get("mag"), s.get("gunname"), " / ".join(l[:110] for l in P.log_since(n0, "reload:", "holsters: RG")[:3])))
    G.picture(folder, "magazine_in_hand")
    _, off = steer(m, "well", 0.3, lambda s: s["mag_w"][:3] if s.get("mag") == 2 else None); time.sleep(1.5); s = evp.fresh_state(); due = (s.get("rack") or {}).get("due")
    P.check((s.get("mag") or 0) % 10 == 0, "in: the magazine's state %s, a rack is %s, rounds %s" % (s.get("mag"), "due" if due else "not due", G.guns()["M1911"]["rounds"])); G.picture(folder, "seated")
    R.pup("set", "rg=0"); time.sleep(0.6); right(AWAY)
    if due:
        hand, off = steer(m, "part", 0.4); R.pup("set", "rg=1"); time.sleep(0.7); R.pup("set", "rt=1"); time.sleep(0.6); s = evp.fresh_state(); g = s["gun_w"]; w = zone(s, "part")["w"]
        back = R.qrot(g[3:7], [0, 0, -0.03]); a, b = evp.to_room(m, w), evp.to_room(m, [w[i] + back[i] for i in range(3)])
        for n in range(1, 6):
            right([hand[k] + n * (b[k] - a[k]) for k in range(3)], 0.4)
            if ((evp.fresh_state(0.3).get("part") or {}).get("p") or 0) >= 0.95: break
        far = (evp.fresh_state(0.3).get("part") or {}).get("p"); G.picture(folder, "slide_back"); R.pup("set", "rt=0"); time.sleep(0.8); R.pup("set", "rg=0"); time.sleep(1.2); s = evp.fresh_state()
        P.check(not (s.get("rack") or {}).get("due", True), "rack: docked %s, pulled to %s, due after it: %s, rounds %s" % (s.get("dock"), far, (s.get("rack") or {}).get("due"), G.guns()["M1911"]["rounds"]))
    right(AWAY); s, said = P.grip_at(P.spots()[LEMI_SPOT]); sp = s.get("spare") or {}
    P.check(s.get("gunname") == "LEMI" and sp.get("out") is True and sp.get("worked") is False, "holster: in the right hand '%s', the spare out %s, worked on %s | %s" % (s.get("gunname"), sp.get("out"), sp.get("worked"), " / ".join(l[:110] for l in said)))
    G.picture(folder, "both")

if __name__ == "__main__":
    atexit.register(M.put_learned_back, M.keep_learned())
    try: main(next((x for x in sys.argv[1:] if x != "empty"), None))
    finally: R.pup("set", "lg=0"); R.pup("set", "rg=0"); R.pup("set", "rt=0"); R.pup("hold", "village")
    print("PASS" if not P.bad else "FAIL: %d of the checks" % len(P.bad)); sys.exit(1 if P.bad else 0)
