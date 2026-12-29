"""magseen.py -- 2026-12-29: IS THE MAGAZINE REALLY DRAWN WHERE THE MOD SAYS IT IS? The other checks ask the mod's own word ("in the left hand"); on
2026-12-29 the word was right and the magazine still sat drawn on the gun, and only the SYG-12's rack check stumbled over it.
    python magseen.py [LEMI M1911 SYG-12 ...]      default those three; about 20 s a gun
Per gun: the magazine out (a pistol by B, a long gun by LG + LT on it), a fresh one from the pouch, the hand held 30 cm and more off the gun:
  hand    the magazine JOINT is near the hand and away from the gun
  floor   let go, it falls and LIES on the floor (the plugin's floormag line)
Then a fresh one goes in, so that the next check starts from a gun with its magazine (2026-12-29: four checks after this one failed on that alone).
Needs Village in play on the OpenXR Simulator (puppet.py run, robot_boot_slot.sh church-lemi) and evp.py run; the app closed."""
import atexit, os, sys, time
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import evp, maground as M, playround as P, rackround as R

NEAR_HAND_M, OFF_GUN_M = 0.25, 0.12

def one(name):
    gun = next(g for g in M.GUNS if g[0].lower() == name.lower())
    P.gun(gun[1]); time.sleep(0.8); m = R.hand_map(); R.pup("hold", "village"); time.sleep(1.0)
    if evp.fresh_state().get("mag") == 0:
        if gun[0] in M.PISTOLS: R.pup("tap", "b", "0.12")
        else:
            ok, hand = P.dock_mag(m); R.pup("tap", "lt", "0.25"); time.sleep(0.7)
            for _ in range(4): hand[1] -= 0.07; R.glide(hand, 0.2)
            R.pup("set", "lg=0")
        time.sleep(2.6)
    if not P.check(evp.fresh_state().get("mag") == 4, "%s: its magazine is out (state %s)" % (name, evp.fresh_state().get("mag"))): return
    R.glide([-0.20, 1.08, -0.02], 0.4); R.pup("set", "lg=1"); time.sleep(0.6); R.glide([-0.25, 1.25, -0.30], 0.4); time.sleep(0.4)
    s = evp.fresh_state(); w = next(z for z in s["zones"] if z["id"] == "well")["w"]
    near, off = evp.dist(s["mag_w"][:3], s["lhand_w"][:3]), evp.dist(s["mag_w"][:3], w)
    P.check(s.get("mag") == 2 and near < NEAR_HAND_M and off > OFF_GUN_M, "%s: DRAWN in the hand: state %s, %.1f cm from the hand, %.1f cm from the gun's well (drawing: %s)" % (name, s.get("mag"), near * 100, off * 100, s.get("magdraw")))
    n0 = P.log_len(); R.pup("set", "lg=0"); time.sleep(2.2)
    P.check(bool(P.log_since(n0, "lies on the floor")), "%s: let go, it lies on the floor" % name)
    R.glide([-0.20, 1.08, -0.02], 0.4); R.pup("set", "lg=1"); time.sleep(0.9); P.into_well(m); R.pup("set", "lg=0"); R.pup("hold", "village"); time.sleep(0.8)
    print("  %s: %s" % (name, "a fresh magazine is in again" if evp.fresh_state().get("mag") == 0 else "NO magazine in it now (state %s): the next check needs one" % evp.fresh_state().get("mag")))

if __name__ == "__main__":
    atexit.register(M.put_learned_back, M.keep_learned())
    for g in sys.argv[1:] or ["LEMI", "M1911", "SYG-12"]: one(g)
    R.pup("set", "lg=0"); R.pup("hold", "village")
    print("MAGSEEN %s (%d fail)" % ("PASS" if not P.bad else "FAIL", len(P.bad))); sys.exit(1 if P.bad else 0)
