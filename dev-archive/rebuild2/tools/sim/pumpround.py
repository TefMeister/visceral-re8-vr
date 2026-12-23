"""pumpround.py -- RE8-223 step 2 (2026-12-22): A PUMP GUN DOES NOT FIRE AGAIN UNTIL IT IS PUMPED, by the robot's hands.
The M1897 (or W870) is put in the hand by the app's "gun:<item>" command. Then:
  1. RT: a shot (if it has shells). EXPECTED: the pump is due.
  2. RT again: EXPECTED no shot (the mod's log has no new shot, the pump still due).
  3. the left hand onto the pump (its zone row, given or found), LG + LT, pulled back, pushed forward, let go.
     EXPECTED: pumped, not due.
  4. RT: EXPECTED a shot, the pump due again.
    python pumpround.py [M1897|W870]
Needs Village in play on the OpenXR Simulator (puppet.py run, robot_boot_slot.sh) and evp.py run; the app closed.
"""
import os, sys, time
HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
import evp, maground as M, rackround as R

GUNS = {"m1897": (2838037082, 3036), "w870": (738899953, 3021), "f2": (4186049118, 3042)}   # the F2: its bolt, the same rule

def lines(n0, *words):
    out = []
    with open(R.LOG, "rb") as f:
        for i, l in enumerate(f):
            if i >= n0 and any(w.encode() in l for w in words): out.append(l.decode("utf-8", "replace").split("[visceral-re8] ")[-1].strip()[:170])
    return out

# 2026-12-23: a real shot kicks the gun back; a dry pull or a pull during the game's own shotgun reload also logs "the shot
# is over", with 0.0 cm (or with an empty gun), and was counted as a shot: the M1897 then read FAIL with no round fired.
# So a shot = the mod's own round count going down by one with the trigger pulled ("rack: ...: a shot").
def shots(n0): return len(lines(n0, ": a shot: its "))

if __name__ == "__main__":
    import atexit
    atexit.register(M.put_learned_back, M.keep_learned())
    name = (sys.argv[1] if len(sys.argv) > 1 else "M1897").lower()
    item, short = GUNS[name]
    n0 = sum(1 for _ in open(R.LOG, "rb"))
    d = evp.load(); M.say(cmd="gun:%d" % item, cmd_seq=int(d.get("cmd_seq", 0)) + 1, puppet=0, lg=0, zone="", pose=None)
    R.pup("hold", "village"); time.sleep(6)
    m = R.hand_map(); R.pup("hold", "village"); time.sleep(1.5)
    s = evp.fresh_state(); rows = [z["id"] for z in s.get("zones", [])]
    print("gun", s.get("gun"), "rows", rows, "rack", s.get("rack"), "moves", s.get("partmoves"))
    row = ((s.get("partmoves") or [{}])[0]).get("row")   # the row that has the move (the pump's "grip", the bolt's "part")
    if row is None: sys.exit("no pump row")
    was_due = bool((s.get("rack") or {}).get("pump"))   # a run may start with the pump already due: then shot 1 is refused too
    if not was_due and (s.get("shells") or {}).get("loaded") == 0:   # given empty: the game loads a shotgun by itself on a dry pull
        R.pup("tap", "rt", "0.3")
        for _ in range(20):   # until its rounds stop going up
            n = (evp.fresh_state(0.8).get("shells") or {}).get("loaded")
            if n and n == (evp.fresh_state(1.2).get("shells") or {}).get("loaded"): break
        was_due = bool((evp.fresh_state().get("rack") or {}).get("pump")); print("0 an empty gun: the game loaded", n, "shells; due", was_due)
    R.pup("tap", "rt", "0.3"); time.sleep(2.0)
    a = shots(n0); s = evp.fresh_state(); print("1 RT: shots so far", a, "rack", s.get("rack"), "(the pump was already due)" if was_due else "")
    R.pup("tap", "rt", "0.3"); time.sleep(2.0)
    b = shots(n0); s = evp.fresh_state(); print("2 RT again: shots so far", b, "rack", s.get("rack"))
    zr, s = R.zone_room(m, row); hand = list(zr); R.glide(hand, 0.8)
    for _ in range(10):
        s = evp.fresh_state(); z = next(z for z in s["zones"] if z["id"] == row)
        if evp.dist(s["lhand_w"][:3], z["w"]) < z["r"] * 0.5: break
        hr, zz = evp.to_room(m, s["lhand_w"][:3]), evp.to_room(m, z["w"])
        hand = [hand[k] + 1.6 * (zz[k] - hr[k]) for k in range(3)]; R.glide(hand, 0.5)
    R.pup("set", "lg=1"); time.sleep(0.7); R.pup("set", "lt=1"); time.sleep(0.6)
    s = evp.fresh_state(); print("3 on the pump (row %s), LG + LT: dock" % row, s.get("dock"), "part", s.get("part"))
    g = s["gun_w"]; zw = next(z for z in s["zones"] if z["id"] == row)["w"]
    d3 = R.qrot(g[3:7], [0, 0, -0.04]); z0 = evp.to_room(m, zw); z1 = evp.to_room(m, [zw[i] + d3[i] for i in range(3)])
    for n in range(1, 7):
        R.glide([hand[k] + n * (z1[k] - z0[k]) for k in range(3)], 0.4)
        if ((evp.fresh_state().get("part") or {}).get("p") or 0) >= 0.95: break
    s = evp.fresh_state(); print("  back: part p", (s.get("part") or {}).get("p"), "rack", s.get("rack"))
    R.glide(hand, 0.5); time.sleep(0.5)
    s = evp.fresh_state(); print("  forward: part p", (s.get("part") or {}).get("p"), "rack", s.get("rack"))
    R.pup("set", "lt=0"); time.sleep(0.5); R.pup("set", "lg=0"); time.sleep(0.8)
    pumped = not (evp.fresh_state().get("rack") or {}).get("pump", True)
    R.pup("hold", "village"); time.sleep(1.2)
    R.pup("tap", "rt", "0.3"); time.sleep(2.0)
    c = shots(n0); s = evp.fresh_state(); print("4 RT after the pump: shots so far", c, "rack", s.get("rack"))
    for l in lines(n0, " rack:"): print("   log:", l)
    ok = a == (0 if was_due else 1) and b == a and pumped and c == a + 1
    print("PASS" if ok else "FAIL", "(shots %d, %d, %d; pumped %s)" % (a, b, c, pumped))
