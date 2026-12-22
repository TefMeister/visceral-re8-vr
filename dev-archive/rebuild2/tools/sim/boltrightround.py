"""boltrightround.py -- RE8-223 (2026-12-22): THE RIGHT HAND WORKS THE F2's BOLT, by the robot's own two hands.
The F2 is put in the hand by the app's "gun:<item>" command (empty). Then:
  A (looks only, an empty gun):
    1. the left hand to the front grip zone, LG, LT. RG: EXPECTED the right hand leaves the grip for the bolt, the rifle
       stays where it is (carried by the left controller), "boltright" on.
    2. RT while the hand is on the bolt: EXPECTED no shot, no dry click handed to the game (the log).
    3. the right controller 9 cm back: EXPECTED the bolt up and pulled; forward: home and down.
    4. the left controller 10 cm to the side: EXPECTED the rifle follows it (slowly), the right hand stays on the bolt.
    5. RG let go: EXPECTED back to the grip, handed over, the rifle where the right controller holds it.
  B (with rounds; pass "rounds"): a magazine in by the left hand (a rack is due), the bolt by the RIGHT hand: racked;
    RT a shot, RT refused, the bolt by the right hand: bolted, RT a shot.
    python boltrightround.py [picture folder] [rounds]
Needs Village in play on the OpenXR Simulator (puppet.py run, robot_boot_slot.sh) and evp.py run; the app closed.
Tefa's learned-hold files are kept and put back (F-507).
"""
import json, os, sys, time
HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
import evp, maground as M, rackround as R, pumpround as P

F2 = 4186049118
PULL_M = 0.09

def cmd(): return json.load(open(os.path.join(HERE, "puppet_cmd.json")))
def br(s): return s.get("boltright") or {}
def pt(s): return s.get("part") or {}

def shot(out, name):
    if not out: return
    try:
        import gameshot; img, _ = gameshot.grab(); img.save(os.path.join(out, name)); print("   picture:", name)
    except Exception as e: print("   no picture:", e)

def front(m):
    """the left hand onto the front grip, LG then LT; True = docked there"""
    grip, s = R.zone_room(m, "grip")
    if grip is None:
        print("   NO front grip zone on this gun (rows: %s)" % ",".join(z["id"] for z in s.get("zones", []))); return False
    R.glide(grip, 0.8); R.pup("set", "lg=1"); time.sleep(1.0); R.pup("set", "lt=1"); time.sleep(0.4)
    s = evp.fresh_state(); print("   the left hand at the front: dock", s.get("dock"))
    return s.get("dock") in (1, "grip")

def stroke(out, tag):
    """RG, the right controller back and forward, RG let go. Returns what was seen."""
    r0 = list(cmd()["right"]); s0 = evp.fresh_state()
    R.pup("set", "rg=1"); time.sleep(0.8)
    s1 = evp.fresh_state(); seen = {"on": br(s1).get("phase") == "on" and br(s1).get("k", 0) >= 0.99}
    seen["hand_went"] = evp.dist(s1["rhand_w"][:3], s0["rhand_w"][:3]); seen["gun_stayed"] = evp.dist(s1["gun_w"][:3], s0["gun_w"][:3])
    print("   RG: boltright %s; the right hand went %.1f cm, the gun %.1f cm; drawn off %.1f mm" % (br(s1), seen["hand_went"] * 100, seen["gun_stayed"] * 100, br(s1).get("drawn_off", -1) * 1000))
    shot(out, "boltright-%s-on.png" % tag)
    back = r0[:2] + [r0[2] + PULL_M]
    R.pup("glide", "right", "%.4f,%.4f,%.4f" % tuple(back), "0.6"); time.sleep(1.2)
    s2 = evp.fresh_state(); seen["pulled"] = pt(s2).get("p", 0); seen["turn"] = pt(s2).get("turn", 0); seen["by"] = pt(s2).get("by")
    seen["hand_rode"] = evp.dist(s2["rhand_w"][:3], s1["rhand_w"][:3])
    print("   the right controller %.0f cm back: pulled %.2f turn %.2f by %s; the hand rode %.1f cm; rack %s" % (PULL_M * 100, seen["pulled"], seen["turn"], seen["by"], seen["hand_rode"] * 100, s2.get("rack")))
    shot(out, "boltright-%s-back.png" % tag)
    R.pup("glide", "right", "%.4f,%.4f,%.4f" % tuple(r0[:3]), "0.6"); time.sleep(1.2)
    s3 = evp.fresh_state(); seen["home"] = pt(s3).get("p", 1)
    print("   forward again: pulled %.2f turn %.2f" % (seen["home"], pt(s3).get("turn", -1)))
    R.pup("set", "rg=0"); time.sleep(1.2)
    s4 = evp.fresh_state(); seen["off"] = br(s4).get("phase") == "off"; seen["gun_back"] = evp.dist(s4["gun_w"][:3], s0["gun_w"][:3])
    print("   RG let go: boltright %s; the gun %.1f cm from where it began; turn %.2f" % (br(s4).get("phase"), seen["gun_back"] * 100, pt(s4).get("turn", -1)))
    seen["ok"] = seen["on"] and seen["hand_went"] > 0.03 and seen["gun_stayed"] < 0.02 and seen["pulled"] >= 0.85 and seen["turn"] >= 0.99 and seen["home"] <= 0.1 and seen["off"] and seen["gun_back"] < 0.03
    return seen

if __name__ == "__main__":
    import atexit
    atexit.register(M.put_learned_back, M.keep_learned())
    args = sys.argv[1:]; rounds = "rounds" in args; args = [a for a in args if a != "rounds"]
    out = args[0] if args else None
    if out: os.makedirs(out, exist_ok=True)
    n0 = sum(1 for _ in open(R.LOG, "rb"))
    d = evp.load(); M.say(cmd="gun:%d" % F2, cmd_seq=int(d.get("cmd_seq", 0)) + 1, puppet=0, lg=0, zone="", pose=None)
    R.pup("hold", "village"); time.sleep(6)
    m = R.hand_map(); R.pup("hold", "village"); time.sleep(1.5)
    s = evp.fresh_state(); print("gun", s.get("gun"), "mag", s.get("mag"), "zones", [z["id"] for z in s.get("zones", [])])
    ok = True
    if rounds:   # the magazine in by the left hand (boltproof.py's step 1)
        R.pup("tap", "b", "0.25"); time.sleep(2.5)
        R.glide([-0.20, 1.08, -0.02]); R.pup("set", "lg=1"); time.sleep(1.0)
        well, _ = R.zone_room(m, "well"); hand = list(well); R.glide(hand, 1.0)
        for _ in range(16):
            s = evp.fresh_state()
            if s.get("mag") != 2: break
            z = next(z for z in s["zones"] if z["id"] == "well")
            mr, wr = evp.to_room(m, s["mag_w"][:3]), evp.to_room(m, z["w"])
            hand = [hand[k] + 1.6 * (wr[k] - mr[k]) for k in range(3)]; R.glide(hand, 0.5)
        time.sleep(1.5); R.pup("set", "lg=0"); time.sleep(0.6)
        s = evp.fresh_state(); kept = (s.get("rack") or {}).get("kept", 0); print("B1 the magazine is in: mag", s.get("mag"), "rack", s.get("rack"))
    print("A1 the left hand to the front, LG + LT:")
    if not front(m): print("FAIL (the left hand did not take the front grip)"); R.pup("set", "lg=0", "lt=0"); R.pup("hold", "village"); sys.exit(1)
    if not rounds:
        print("A2 RG, then RT while the hand is on the bolt:")
        R.pup("set", "rg=1"); time.sleep(0.8); a0 = P.shots(n0); R.pup("tap", "rt", "0.3"); time.sleep(1.5); a1 = P.shots(n0)
        print("   shots before %d after %d; boltright %s" % (a0, a1, br(evp.fresh_state())))
        R.pup("set", "rg=0"); time.sleep(1.2); ok = ok and a1 == a0
        print("A3 the stroke:")
        st = stroke(out, "empty"); ok = ok and st["ok"]
        print("A4 the left controller 10 cm to the side while the right hand is on the bolt:")
        l0 = list(cmd()["left"]); s0 = evp.fresh_state()
        R.pup("set", "rg=1"); time.sleep(0.8)
        R.pup("glide", "left", "%.4f,%.4f,%.4f" % (l0[0] - 0.10, l0[1], l0[2]), "0.5"); time.sleep(0.25)
        sa = evp.fresh_state(0.05); time.sleep(1.6); sb = evp.fresh_state()
        early, late = evp.dist(sa["gun_w"][:3], s0["gun_w"][:3]), evp.dist(sb["gun_w"][:3], s0["gun_w"][:3])
        print("   the gun went %.1f cm soon after, %.1f cm in the end (slow to follow: the first is the smaller); boltright %s" % (early * 100, late * 100, br(sb)))
        shot(out, "boltright-carried-aside.png")
        R.pup("glide", "left", "%.4f,%.4f,%.4f" % tuple(l0[:3]), "0.5"); time.sleep(1.8)
        R.pup("set", "rg=0"); time.sleep(1.2)
        ok = ok and 0.05 < late < 0.16 and early < late
    else:
        print("B2 the rack by the right hand:")
        st = stroke(out, "rack"); s = evp.fresh_state(); racked = not (s.get("rack") or {}).get("due", True); print("   rack", s.get("rack"))
        R.pup("tap", "rt", "0.3"); time.sleep(2.0); a = P.shots(n0)
        R.pup("tap", "rt", "0.3"); time.sleep(2.0); b = P.shots(n0)
        print("B3 RT, RT: shots", a, b, "rack", evp.fresh_state().get("rack"))
        st2 = stroke(out, "after-shot"); bolted = not (evp.fresh_state().get("rack") or {}).get("pump", True)
        R.pup("tap", "rt", "0.3"); time.sleep(2.0); c = P.shots(n0)
        thrown = len(P.lines(n0, "the spent case is thrown now"))
        print("   RT after the bolt: shots %d; cases thrown at the back %d" % (c, thrown))
        ok = kept > 0 and racked and st["ok"] and st2["ok"] and a == 1 and b == 1 and bolted and c == 2
        print("   (kept %d, racked %s, strokes %s %s, shots %d %d %d, bolted %s)" % (kept, racked, st["ok"], st2["ok"], a, b, c, bolted))
    R.pup("set", "lt=0", "lg=0"); time.sleep(0.5); R.pup("hold", "village")
    for l in P.lines(n0, "boltright:", " rack:", "partmove: the bolt", "joint writer:"): print("   log:", l)
    print("PASS" if ok else "FAIL")
