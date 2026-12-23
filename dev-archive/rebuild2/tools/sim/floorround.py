"""floorround.py -- RE8-222 (2026-12-22): THE DROPPED MAGAZINE LIES ON THE FLOOR.
The gun named is put in the hand (the app's "gun:<item>" command). Then, with the robot's own hands:
  1. a fresh magazine from the pouch into the well (a gun given this way has none seated with rounds), so the second
     copy has had time to be made;
  2. B with no hand under the magazine: it drops. EXPECTED: floormag n = 1, its height a few cm above the floor (floormag.txt), within
     60 cm of the gun sideways; the head looks down and a picture is taken.
  3. another gun in hand: EXPECTED still n = 1 (it stays drawn); the first gun back.
    python floorround.py [name] [picture folder]        name as in maground.py (default M1911)
Needs Village in play on the OpenXR Simulator (puppet.py run, robot_boot_slot.sh) and evp.py run; the app closed.
"""
import os, sys, time
HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
import evp, maground as M, rackround as R, pumpround as P

def give(item):
    d = evp.load(); M.say(cmd="gun:%d" % item, cmd_seq=int(d.get("cmd_seq", 0)) + 1, puppet=0, lg=0, zone="", pose=None)
    R.pup("hold", "village"); time.sleep(6)

if __name__ == "__main__":
    import atexit
    atexit.register(M.put_learned_back, M.keep_learned())
    name = (sys.argv[1] if len(sys.argv) > 1 else "M1911").lower()
    out = sys.argv[2] if len(sys.argv) > 2 else None
    gun = next(g for g in M.GUNS if g[0].lower() == name)
    n0 = sum(1 for _ in open(R.LOG, "rb"))
    give(gun[1])
    m = R.hand_map(); R.pup("hold", "village"); time.sleep(1.5)
    s = evp.fresh_state(); print("gun", s.get("gun"), "mag", s.get("mag"), "floormag", s.get("floormag"))
    R.pup("tap", "b", "0.12"); time.sleep(2.5)
    f1 = evp.fresh_state().get("floormag") or {}
    print("0 B (the given gun's own magazine drops): floormag", f1)
    R.glide([-0.20, 1.08, -0.02]); R.pup("set", "lg=1"); time.sleep(1.0)
    well, _ = R.zone_room(m, "well"); hand = list(well); R.glide(hand, 1.0)
    for _ in range(16):
        s = evp.fresh_state()
        if s.get("mag") != 2: break
        z = next(z for z in s["zones"] if z["id"] == "well")
        mr, wr = evp.to_room(m, s["mag_w"][:3]), evp.to_room(m, z["w"])
        hand = [hand[k] + 1.6 * (wr[k] - mr[k]) for k in range(3)]; R.glide(hand, 0.5)
    time.sleep(1.5); R.pup("set", "lg=0"); time.sleep(0.5); R.pup("hold", "village"); time.sleep(4)
    s = evp.fresh_state(); print("1 a fresh magazine is in: mag", s.get("mag"), "floormag", s.get("floormag"))
    before = (s.get("floormag") or {}).get("landed", 0)
    R.pup("tap", "b", "0.12"); time.sleep(2.5)
    s = evp.fresh_state(); f = s.get("floormag") or {}; g = s.get("gun_w") or [0, 0, 0]
    side = ((f.get("at", [0, 0, 0])[0] - g[0]) ** 2 + (f.get("at", [0, 0, 0])[2] - g[2]) ** 2) ** 0.5
    drop = g[1] - f.get("at", [0, 0, 0])[1]
    print("2 B, nobody under it: mag", s.get("mag"), "floormag", f, "| %.2f m to the side of the gun, %.2f m under it" % (side, drop))
    if out:
        os.makedirs(out, exist_ok=True)
        try:
            # 2026-12-23: the free camera beside the magazine: from the player's own eyes the jacket hid the spot
            import gameshot, gunview
            d = evp.load(); d["fly"] = 1; evp.save(d); time.sleep(2.0); rm = evp.room_map(); at = f["at"]
            try:
                gunview.look(at, [at[0] + 0.05, at[1] + 0.45, at[2] + 0.30], rm); time.sleep(1.2)
                gameshot.grab()[0].save(os.path.join(out, "floormag-%s.png" % name)); print("   picture: floormag-%s.png" % name)
            finally:
                evp.head([0.0, 1.7, 0.0, 0.0, 0.0]); time.sleep(0.6)   # the head home BEFORE the camera is let go, or the body walks after it
                d = evp.load(); d["fly"] = 0; evp.save(d); time.sleep(0.8)
        except Exception as e: print("   no picture:", e)
    other = next(g for g in M.GUNS if g[0] != gun[0] and g[0] == "LEMI") if gun[0] != "LEMI" else M.GUNS[1]
    give(other[1])
    f2 = evp.fresh_state().get("floormag") or {}
    print("3 the %s in hand: floormag" % other[0], f2)
    give(gun[1])
    for l in P.lines(n0, " floormag:", "pool: the second magazine", "pool: no room"): print("   log:", l)
    ok = f.get("landed", 0) == before + 1 and f.get("n", 0) >= 1 and f.get("copy") and 0.0 < f.get("at", [0, 9, 0])[1] - f.get("floor_y", 0) < 0.06 and side < 0.6 and 0.5 < drop < 2.0 and f2.get("n", 0) >= 1
    print("PASS" if ok else "FAIL", "(landed %d -> %d, lying %d, the second copy made: %s)" % (before, f.get("landed", 0), f.get("n", 0), f.get("copy")))
