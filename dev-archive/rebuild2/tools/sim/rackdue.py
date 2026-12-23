"""rackdue.py -- RE8-223, the load case of b306 (2026-12-23): LEAVE A GUN WITH A RACK DUE, then stop.
The gun named is put in the hand by the app's "gun:<item>" command (a gun given this way is empty). With the robot's own
left hand: B drops the magazine, a fresh one from the pouch goes into the well. EXPECTED: rack due, kept > 0. Nothing is
racked. Then load a save by hand or by robot and run:
    python rackdue.py after        prints the rack, the gun and the mod's log lines about the new player
    python rackdue.py <name>       name as in maground.py; a gun not used yet in this run (it must be empty)
Needs Village in play on the OpenXR Simulator (puppet.py run, robot_boot_slot.sh) and evp.py run; the app closed.
"""
import os, sys, time
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import evp, maground as M, rackround as R

def due(name):
    gun = next(g for g in M.GUNS if g[0].lower() == name.lower())
    kept_files = M.keep_learned()
    try:
        d = evp.load(); M.say(cmd="gun:%d" % gun[1], cmd_seq=int(d.get("cmd_seq", 0)) + 1, puppet=0, lg=0, zone="", pose=None)
        R.pup("hold", "village"); time.sleep(6)
        m = R.hand_map(); R.pup("hold", "village"); time.sleep(1.5)
        R.pup("tap", "b", "0.12"); time.sleep(2.5)
        R.glide([-0.20, 1.08, -0.02]); R.pup("set", "lg=1"); time.sleep(1.0)
        well, _ = R.zone_room(m, "well"); hand = list(well); R.glide(hand, 1.0)
        for _ in range(16):
            s = evp.fresh_state()
            if s.get("mag") != 2: break
            z = next(z for z in s["zones"] if z["id"] == "well")
            mr, wr = evp.to_room(m, s["mag_w"][:3]), evp.to_room(m, z["w"])
            hand = [hand[k] + 1.6 * (wr[k] - mr[k]) for k in range(3)]; R.glide(hand, 0.5)
        time.sleep(1.5); R.pup("set", "lg=0"); time.sleep(0.6); R.pup("hold", "village"); time.sleep(0.8)
    finally: M.put_learned_back(kept_files)
    s = evp.fresh_state(); r = s.get("rack") or {}
    print("gun", s.get("gun"), "mag", s.get("mag"), "rack", r)
    print("READY FOR THE LOAD" if r.get("due") and r.get("kept", 0) > 0 else "NOT READY (no rack due)")

def after():
    s = evp.fresh_state(); print("gun", s.get("gun"), "mag", s.get("mag"), "rack", s.get("rack"))
    words = (b"ready: the player", b"a new player", b"rack:", b"magazine is in", b"kept", b"gun: ")
    with open(R.LOG, "rb") as f: rows = [l.decode("utf-8", "replace") for l in f if any(w in l for w in words)]
    for l in rows[-25:]: print("  ", l[12:24], l.split("[visceral-re8] ")[-1].strip()[:200])

if __name__ == "__main__":
    a = sys.argv[1:]
    if not a: print(__doc__)
    elif a[0] == "after": after()
    else: due(a[0])
