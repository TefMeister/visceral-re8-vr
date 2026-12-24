"""spareround.py -- RE8-253 (2026-12-24): A SPARE IN THE HAND GOES IN AFTER B AWAY FROM THE GUN. By the robot's own left hand.
  1. LG at the pouch with the gun's magazine still in: a SPARE in the hand (state 10).
  2. the hand out to the side, B: the gun's magazine drops. EXPECTED: about a second later the spare IS the magazine in the
     hand (state 2), one magazine, not two.
  3. the hand to the well. EXPECTED: it goes in (state 0).
    python spareround.py [name]          name as in maground.py (default M1911)
Needs Village in play on the OpenXR Simulator (puppet.py run, robot_boot_slot.sh) and evp.py run; the app closed.
"""
import atexit, os, sys, time
HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
import evp, maground as M, rackround as R

if __name__ == "__main__":
    atexit.register(M.put_learned_back, M.keep_learned())
    name = (sys.argv[1] if len(sys.argv) > 1 else "M1911").lower(); gun = next(g for g in M.GUNS if g[0].lower() == name)
    d = evp.load(); M.say(cmd="gun:%d" % gun[1], cmd_seq=int(d.get("cmd_seq", 0)) + 1, puppet=0, lg=0, zone="", pose=None)
    R.pup("hold", "village"); time.sleep(6); m = R.hand_map(); R.pup("hold", "village"); time.sleep(1.5)
    if evp.fresh_state().get("mag") != 0: sys.exit("the gun came without its magazine: seat one first (rackround.py)")
    R.glide([-0.20, 1.08, -0.02]); R.pup("set", "lg=1"); time.sleep(1.0); spare = evp.fresh_state().get("mag"); print("1 LG at the pouch:", spare, "(10 = a spare in the hand)")
    R.glide([-0.35, 1.25, -0.25], 0.6); R.pup("tap", "b", "0.12"); time.sleep(2.0); held = evp.fresh_state().get("mag"); print("2 B away from the gun:", held, "(2 = the magazine in the hand)")
    well, _ = R.zone_room(m, "well"); hand = list(well); R.glide(hand, 1.0)
    for _ in range(16):
        s = evp.fresh_state()
        if s.get("mag") != 2: break
        z = next(z for z in s["zones"] if z["id"] == "well"); mr, wr = evp.to_room(m, s["mag_w"][:3]), evp.to_room(m, z["w"])
        hand = [hand[k] + 1.6 * (wr[k] - mr[k]) for k in range(3)]; R.glide(hand, 0.5)
    time.sleep(1.5); s = evp.fresh_state(); print("3 at the well: state", s.get("mag"), "(0 = seated), rack", s.get("rack"))
    R.pup("set", "lg=0"); time.sleep(0.6); R.pup("hold", "village")
    print("PASS" if (spare, held, s.get("mag")) == (10, 2, 0) else "FAIL (%s, %s, %s)" % (spare, held, s.get("mag")))
