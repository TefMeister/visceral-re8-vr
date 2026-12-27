"""steerround.py -- 2026-12-27 (RE8-346): DOES A LONG GUN FOLLOW THE LEFT HAND THAT HOLDS ITS FRONT? About a minute a gun.
A long gun in the right hand, the left hand docked on its front grip (LG held). The LEFT controller is then moved 10 cm to
the side and 10 cm up while the right one stays: the gun must turn by about the angle that move makes at the hold's distance
from the right hand (10 cm at 43 cm = 13 deg), come back when the hand comes back, and swing back to the right hand alone
when LG is let go.
    python steerround.py [F2|WCX|Dragoon|SYG-12|M1897|W870|LEMI ...]     default F2; several names = one after the other
"F2:mag" = the left hand on the rifle's seated MAGAZINE instead of its front: it must steer too (Tefa 2026-12-27: "left hand on
the long weapon mag must still steer the weapon ... only taking the mag out makes the right hand steer the gun").
A pistol (LEMI) is the counter-check: its magazine hold must NOT turn it.
Prints PASS / FAIL per gun. b322 (before the steering was built) measured 0.07 deg here.
Needs Village in play on the OpenXR Simulator (puppet.py run, robot_boot_slot.sh church-lemi) and evp.py run; the app closed.
"""
import math, os, sys, time
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import evp, playround as P, rackround as R, maground as M

LONG = {"f2": 4186049118, "wcx": 3003110346, "dragoon": 2146816802, "syg-12": 241847407, "m1897": 2838037082, "w870": 738899953}
SHORT = {"lemi": 97158149, "m1911": 2735256250}
MOVE_M = 0.10


def turn_deg(a, b):
    d = min(1.0, abs(sum(a[3 + k] * b[3 + k] for k in range(4))))
    return math.degrees(2 * math.acos(d))


def one(name):
    import zoneround as Z
    name, _, on_row = name.partition(":")   # "F2:mag" = the left hand on the rifle's seated magazine (it steers too, Tefa 2026-12-27)
    key = name.lower()
    long_gun = key in LONG
    item = LONG.get(key) or SHORT.get(key)
    if item is None: print("FAIL %s: not a gun this check knows" % name); return False
    P.gun(item); m = R.hand_map(); R.pup("hold", "village"); time.sleep(1.5)
    s = evp.fresh_state(); print("in hand: %s; zones: %s" % (s.get("gunname"), [z.get("id") for z in s.get("zones", [])]))
    row = on_row or ("grip" if long_gun else "mag")
    Z.load_helpers(); o, how = Z.palm_offset(m, [row]); print("the hand is steered by " + how)
    z, _ = R.zone_room(m, row)
    if z is None: print("FAIL %s: it has no '%s' zone to take" % (name, row)); return False
    hand = [z[k] - o[k] for k in range(3)]; R.glide(hand, 0.8); R.pup("set", "lg=1"); time.sleep(1.2)
    s0 = evp.fresh_state(0.5); dock = s0.get("dock"); print("dock: %s (1 = the front grip, 4 = the magazine)" % dock)
    if not dock: print("FAIL %s: the left hand did not dock (dock %s)" % (name, dock)); R.pup("set", "lg=0"); return False
    g0 = s0["gun_w"]; r0, l0 = s0.get("rhand_w"), s0.get("lhand_w")
    reach = evp.dist(l0[:3], r0[:3]) if r0 and l0 else 0.43
    want = math.degrees(math.atan2(MOVE_M, reach)) if reach > 0.05 else 0.0
    ok, turns = True, []
    for label, d in (("10 cm to the side", [MOVE_M, 0, 0]), ("10 cm up", [0, MOVE_M, 0]), ("back where it was", [0, 0, 0])):
        R.glide([hand[k] + d[k] for k in range(3)], 0.6); time.sleep(0.8); s = evp.fresh_state(0.5)
        g = s["gun_w"]; t = turn_deg(g0, g); turns.append(t)
        print("the left controller %s: the gun turned %.2f deg and moved %.1f mm; dock %s" % (label, t, evp.dist(g0[:3], g[:3]) * 1000, s.get("dock")))
        if s.get("dock") != dock: ok = False; print("  FAIL: the hand came off (dock %s)" % s.get("dock"))
    if long_gun:
        # the room's axes are not the gun's: a move partly along the barrel turns it less, so half the full angle is the floor
        for t in turns[:2]:
            if not (want * 0.5 <= t <= want * 1.4): ok = False; print("  FAIL: %.2f deg is not between half and 1.4 times the %.1f deg that 10 cm makes at %.0f cm" % (t, want, reach * 100))
        if turns[2] > 1.0: ok = False; print("  FAIL: the hand back where it was leaves the gun %.2f deg off" % turns[2])
    else:
        for t in turns:
            if t > 1.0: ok = False; print("  FAIL: a pistol turned %.2f deg with the left hand (it must not be steered)" % t)
    # LG let go, the hand left where it is 10 cm to the side: the gun swings back to the right hand alone
    R.glide([hand[0] + MOVE_M, hand[1], hand[2]], 0.6); time.sleep(0.6); held = evp.fresh_state(0.5)["gun_w"]
    R.pup("set", "lg=0"); time.sleep(0.8); free = evp.fresh_state(0.5)["gun_w"]
    back = turn_deg(held, free)
    print("LG let go with the hand 10 cm to the side: the gun turned %.2f deg back to the right hand alone" % back)
    if long_gun and back < want * 0.5: ok = False; print("  FAIL: the gun did not swing back")
    R.pup("hold", "village"); time.sleep(0.8)
    print("%s %s: %s" % ("PASS" if ok else "FAIL", name + (" (" + row + ")" if on_row else ""), ("the gun follows the left hand (%.1f and %.1f deg for 10 cm at %.0f cm, %.1f expected) and comes back" % (turns[0], turns[1], reach * 100, want)) if long_gun else "a pistol is not steered by the left hand"))
    return ok


if __name__ == "__main__":
    import atexit
    atexit.register(M.put_learned_back, M.keep_learned())   # the robot's own first grips are not left in Tefa's files
    names = sys.argv[1:] or ["F2"]
    res = [one(n) for n in names]
    print("%d of %d pass" % (sum(res), len(res)))
    sys.exit(0 if all(res) else 1)
