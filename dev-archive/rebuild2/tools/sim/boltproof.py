"""boltproof.py -- RE8-223 (2026-12-22): THE F2's BOLT: its lift before the pull, the rack, the shot refused until the
bolt is worked, the spent case leaving when the bolt is at the back.
The F2 is put in the hand by the app's "gun:<item>" command (empty). Then:
  1. the robot's own left hand: B (magazine out), LG at the pouch, the magazine into the well. EXPECTED: a rack due.
  2. the APP's hand on the bolt (row "part", move "rack"; the robot's own hand lands in the magazine's zone on this gun):
     the slider 0 -> full -> 0, the bolt's turn read at each stop, a picture at rest and at the back. EXPECTED: turn 1
     while pulled, 0 at home, racked.
  3. RT: a shot. RT: refused. The slider full and back: the case thrown at the back (the log), bolted. RT: a shot.
    python boltproof.py [picture folder]
Needs Village in play on the OpenXR Simulator (puppet.py run, robot_boot_slot.sh) and evp.py run; the app closed.
"""
import os, sys, time
HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
import evp, maground as M, rackround as R, pumpround as P

SEQ = [0]
def app(**kw):
    M.say(**kw); time.sleep(0.9)
    s = evp.fresh_state(); pt = s.get("part") or {}
    return s, pt

def slider(step, steps, tag, shot=None):
    s, pt = app(puppet=1, lg=1, zone="part", move="rack", step=step, pose=None)
    print("   slider %2d of %d (%s): pulled %.2f turn %.2f by %s rack %s" % (step, steps, tag, pt.get("p", -1), pt.get("turn", -1), pt.get("by"), s.get("rack")))
    if shot:
        try:
            import gameshot; img, _ = gameshot.grab(); img.save(shot); print("   picture:", os.path.basename(shot))
        except Exception as e: print("   no picture:", e)
    return pt

def stroke(steps, out, tag):
    slider(0, steps, "at rest", out and os.path.join(out, "bolt-%s-rest.png" % tag))
    slider(steps // 2, steps, "half")
    back = slider(steps, steps, "at the back", out and os.path.join(out, "bolt-%s-back.png" % tag))
    slider(steps // 2, steps, "half, forward")
    slider(0, steps, "home")
    s, pt = app(puppet=0, lg=0, zone="", move="", step=0, pose=None)
    time.sleep(0.6); pt = (evp.fresh_state().get("part") or {})
    print("   the app let go: pulled %.2f turn %.2f by %s" % (pt.get("p", -1), pt.get("turn", -1), pt.get("by")))
    return back.get("turn", 0) >= 0.99 and pt.get("turn", 1) <= 0.01

if __name__ == "__main__":
    import atexit
    atexit.register(M.put_learned_back, M.keep_learned())
    out = sys.argv[1] if len(sys.argv) > 1 else None
    if out: os.makedirs(out, exist_ok=True)
    n0 = sum(1 for _ in open(R.LOG, "rb"))
    d = evp.load(); M.say(cmd="gun:%d" % 4186049118, cmd_seq=int(d.get("cmd_seq", 0)) + 1, puppet=0, lg=0, zone="", pose=None)
    R.pup("hold", "village"); time.sleep(6)
    m = R.hand_map(); R.pup("hold", "village"); time.sleep(1.5)
    s = evp.fresh_state(); print("gun", s.get("gun"), "mag", s.get("mag"), "rack", s.get("rack"), "moves", s.get("partmoves"))
    steps = 60   # a move's length when tracks.json names none for this gun (puppet.cpp DEFAULT_STEPS)
    R.pup("tap", "b", "0.12"); time.sleep(2.5)
    R.glide([-0.20, 1.08, -0.02]); R.pup("set", "lg=1"); time.sleep(1.0)
    well, _ = R.zone_room(m, "well"); hand = list(well); R.glide(hand, 1.0)
    for _ in range(16):
        s = evp.fresh_state()
        if s.get("mag") != 2: break
        z = next(z for z in s["zones"] if z["id"] == "well")
        mr, wr = evp.to_room(m, s["mag_w"][:3]), evp.to_room(m, z["w"])
        hand = [hand[k] + 1.6 * (wr[k] - mr[k]) for k in range(3)]; R.glide(hand, 0.5)
    time.sleep(1.5); R.pup("set", "lg=0"); time.sleep(0.5); R.pup("hold", "village"); time.sleep(1.5)
    s = evp.fresh_state(); kept = (s.get("rack") or {}).get("kept", 0)
    print("1 the magazine is in: mag", s.get("mag"), "rack", s.get("rack"))
    print("2 the rack, by the app's hand on the bolt:")
    lift1 = stroke(steps, out, "rack")
    s = evp.fresh_state(); racked = not (s.get("rack") or {}).get("due", True); print("  rack", s.get("rack"))
    R.pup("hold", "village"); time.sleep(1.2)
    R.pup("tap", "rt", "0.3"); time.sleep(2.0); a = P.shots(n0)
    R.pup("tap", "rt", "0.3"); time.sleep(2.0); b = P.shots(n0)
    s = evp.fresh_state(); print("3 RT, RT: shots", a, b, "rack", s.get("rack"))
    lift2 = stroke(steps, out, "after-shot")
    bolted = not (evp.fresh_state().get("rack") or {}).get("pump", True)
    R.pup("hold", "village"); time.sleep(1.2)
    R.pup("tap", "rt", "0.3"); time.sleep(2.0); c = P.shots(n0)
    print("  RT after the bolt: shots", c)
    for l in P.lines(n0, " rack:", " eject:", "partmove: the bolt", "partmove: a bolt"): print("   log:", l)
    thrown = len(P.lines(n0, "the spent case is thrown now"))
    ok = kept > 0 and racked and lift1 and lift2 and a == 1 and b == 1 and bolted and c == 2
    print("PASS" if ok else "FAIL", "(kept %d, racked %s, lift %s %s, shots %d %d %d, bolted %s, cases thrown at the back %d)" % (kept, racked, lift1, lift2, a, b, c, bolted, thrown))
