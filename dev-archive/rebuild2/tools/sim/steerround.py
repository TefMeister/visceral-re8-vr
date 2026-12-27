"""steerround.py -- 2026-12-27 (RE8-344): DOES A LONG GUN FOLLOW THE LEFT HAND THAT HOLDS IT? About a minute.
The F2 rifle in the right hand, the left hand docked on its grip (LG held). The LEFT controller is then moved 10 cm to the
side and 10 cm up while the right one stays: how far did the gun turn and move, and where did the game's left hand go?
    python steerround.py
Prints what was measured; it is a question, not a pass / fail. Needs Village in play on the OpenXR Simulator (puppet.py run,
robot_boot_slot.sh church-lemi) and evp.py run; the app closed.
"""
import math, os, sys, time
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import evp, playround as P, rackround as R

F2 = 4186049118


def turn_deg(a, b):
    d = min(1.0, abs(sum(a[3 + k] * b[3 + k] for k in range(4))))
    return math.degrees(2 * math.acos(d))


if __name__ == "__main__":
    import zoneround as Z
    P.gun(F2); m = R.hand_map(); R.pup("hold", "village"); time.sleep(1.5)
    s = evp.fresh_state(); print("in hand: %s; zones: %s" % (s.get("gunname"), [z.get("id") for z in s.get("zones", [])]))
    Z.load_helpers(); o, how = Z.palm_offset(m, ["grip"]); print("the hand is steered by " + how)
    z, _ = R.zone_room(m, "grip"); hand = [z[k] - o[k] for k in range(3)]; R.glide(hand, 0.8); R.pup("set", "lg=1"); time.sleep(1.0)
    s0 = evp.fresh_state(0.5); print("dock: %s (1 = the grip)" % s0.get("dock"))
    for name, d in (("10 cm to the side", [0.10, 0, 0]), ("10 cm up", [0, 0.10, 0]), ("back where it was", [0, 0, 0])):
        R.glide([hand[k] + d[k] for k in range(3)], 0.6); time.sleep(0.6); s = evp.fresh_state(0.5)
        g0, g = s0["gun_w"], s["gun_w"]; l0, l = s0.get("lhand_w"), s.get("lhand_w")
        print("the left controller %s: the gun turned %.2f deg and moved %.1f mm; the game's left hand moved %s mm; dock %s" % (
            name, turn_deg(g0, g), evp.dist(g0[:3], g[:3]) * 1000, "%.1f" % (evp.dist(l0[:3], l[:3]) * 1000) if l0 and l else "?", s.get("dock")))
    R.pup("set", "lg=0"); time.sleep(0.6); R.pup("hold", "village")
