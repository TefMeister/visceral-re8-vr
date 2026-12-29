"""rackround.py -- RE8-223 step 1 (2026-12-22): AN EMPTY GUN NEEDS A RACK AFTER ITS MAGAZINE, by the robot's own left hand.
The gun named is put in the hand by the app's "gun:<item>" command (a gun given this way is empty). Then, with the
robot's real hands (no app hand):
  1. B with no hand under the magazine: it drops out.
  2. the left hand to the ammo pouch, LG: a fresh magazine in the hand.
  3. the hand to the well: the magazine goes in. EXPECTED: "rack" due, rounds kept > 0, the gun's own count still 0.
  4. LG let go; the hand to the part's zone (row "part"), LG, LT, pulled back along the gun, LT and LG let go.
     EXPECTED: rack not due any more, the gun's count = the kept rounds.
    python rackround.py [name]          name as in maground.py (default M1911)
Needs Village in play on the OpenXR Simulator (puppet.py run, robot_boot_slot.sh) and evp.py run; the app closed.
"""
import os, subprocess, sys, time
HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
import evp, maground as M

LOG = os.path.join(os.path.dirname(os.path.dirname(os.path.dirname(evp.DATA))), "re2_framework_log.txt")

def pup(*a): subprocess.run([sys.executable, os.path.join(HERE, "puppet.py")] + list(a), capture_output=True)

def qrot(q, v):
    x, y, z, w = q
    tx, ty, tz = 2 * (y * v[2] - z * v[1]), 2 * (z * v[0] - x * v[2]), 2 * (x * v[1] - y * v[0])
    return [v[0] + w * tx + (y * tz - z * ty), v[1] + w * ty + (z * tx - x * tz), v[2] + w * tz + (x * ty - y * tx)]

def load(n):
    """n rounds into the gun in hand by the gun's own reload(n), out of the carried ones (0 = emptied); q_load.lua"""
    import probe
    return probe.run(open(os.path.join(HERE, "q_load.lua"), encoding="utf-8").read().replace("0 --[[N]]", str(n))).strip().split("LOADED ")[-1]

def palm_w(s):
    """the left palm's middle: zones are measured from it (griprules.h PALM_FROM_WRIST_M). 2026-12-29: by the wrist the palm hung 7.6 cm under the slide,
    by the trigger guard, and the LEMI's tall magazine zone took it; Tefa's own slide takes had the palm at the slide's height, 14 cm from that zone."""
    h = s["lhand_w"]; d = qrot(h[3:7], [0.047, 0, 0]); return [h[i] + d[i] for i in range(3)]

def loaded_lines(n0):
    out = []
    with open(LOG, "rb") as f:
        for i, l in enumerate(f):
            if i >= n0 and (b"rack:" in l or b"reload: a " in l): out.append(l.decode("utf-8", "replace").split("[visceral-re8] ")[-1].strip()[:200])
    return out

def glide(room, s=0.8): pup("glide", "left", "%.4f,%.4f,%.4f" % tuple(room), str(s)); time.sleep(s + 0.5)

def hand_map():
    """the room in the game world, measured with the LEFT hand: it is glided to two room points 30 cm apart and the
    drawn hand read at each; the turn comes from the two differences (the controller-to-hand offset cancels), the
    origin from the head. 2026-12-22: evp.room_map() moves the pretend HEAD and reads the camera, and in some runs the
    camera does not follow the head at all (went_m 0.000): its turn was then noise and the robot steered the wrong way."""
    import math
    pa, pb = [-0.30, 1.30, -0.35], [0.00, 1.30, -0.35]
    glide(pa, 0.6); time.sleep(0.6); wa = evp.fresh_state()["lhand_w"][:3]
    glide(pb, 0.6); time.sleep(0.6); s = evp.fresh_state(); wb = s["lhand_w"][:3]
    yaw = math.atan2(wb[2] - wa[2], wb[0] - wa[0]) - math.atan2(pb[2] - pa[2], pb[0] - pa[0])
    c, sn = math.cos(yaw), math.sin(yaw)
    cam, head = s["cam_w"], s.get("hmd_room") or [0.0, 1.7, 0.0]
    if os.environ.get("PUPPET_HEAD") == "real": head = [0.0, 1.7, 0.0]   # 2026-12-24: the hands' places are written against a head there (puppet.py)
    origin = [cam[0] - (c * head[0] - sn * head[2]), cam[1] - head[1], cam[2] - (sn * head[0] + c * head[2])]
    went = evp.dist(wa, wb)
    if not 0.2 < went < 0.4: print("   WARNING: the hand went %.2f m for a 0.30 m glide: the map may be off" % went)
    return {"yaw": yaw, "origin": origin, "went_m": went}

def zone_room(m, row):
    s = evp.fresh_state()
    z = next((z for z in s.get("zones", []) if z["id"] == row), None)
    return (evp.to_room(m, z["w"]) if z else None), s

if __name__ == "__main__":
    name = (sys.argv[1] if len(sys.argv) > 1 else "M1911").lower()
    gun = next(g for g in M.GUNS if g[0].lower() == name)
    n0 = sum(1 for _ in open(LOG, "rb"))
    import atexit
    atexit.register(M.put_learned_back, M.keep_learned())   # the robot's own first grips are not left in Tefa's files
    d = evp.load(); M.say(cmd="gun:%d" % gun[1], cmd_seq=int(d.get("cmd_seq", 0)) + 1, puppet=0, lg=0, zone="", pose=None)
    pup("hold", "village"); time.sleep(6)
    m = hand_map()
    pup("hold", "village"); time.sleep(1.5)
    if "empty" in sys.argv[2:]:   # 2026-12-23: a gun that came with rounds (the save's LEMI) is shot empty first, or no rack is due
        for _ in range(24):
            pup("tap", "rt", "0.12"); time.sleep(0.55)
            if ((evp.fresh_state().get("part") or {}).get("game_p") or 0) > 0.6: break   # the slide stays back: empty
        time.sleep(0.8); print("shot empty after", _ + 1, "pulls; slide", (evp.fresh_state().get("part") or {}).get("game_p"))
    s = evp.fresh_state(); print("gun", s.get("gun"), "mag", s.get("mag"), "rack", s.get("rack"), "part", (s.get("part") or {}).get("game_p"))
    if gun[0] in M.PISTOLS:
        pup("tap", "b", "0.12"); time.sleep(2.5)
        print("1 B, nobody under it: mag", evp.fresh_state().get("mag"))
    else:   # 2026-12-26 (RE8-286): a long gun's magazine goes by the left hand on it + LG + the LEFT TRIGGER; B does nothing to it
        pup("tap", "b", "0.12"); time.sleep(1.0); print("1a B on a long gun: mag", evp.fresh_state().get("mag"), "(0 = it stayed in, as it must)")
        import playround as P
        ok, hand = P.dock_mag(m); pup("tap", "lt", "0.25"); time.sleep(0.7)
        for _ in range(5): hand[1] -= 0.06; glide(hand, 0.2)
        print("1b the hand on it (%s), LG + LT, pulled down: mag" % ok, evp.fresh_state().get("mag"))
        pup("set", "lg=0"); time.sleep(2.5)
        print("1c let go: mag", evp.fresh_state().get("mag"))
    glide([-0.20, 1.08, -0.02]); pup("set", "lg=1"); time.sleep(1.0)
    print("2 LG at the pouch: mag", evp.fresh_state().get("mag"))
    well, _ = zone_room(m, "well")
    if well is None: sys.exit("no well zone")
    hand = list(well); glide(hand, 1.0)
    for _ in range(16):   # the MAGAZINE must reach the well, and it sits a hand's width off the controller: steer by it
        s = evp.fresh_state()
        if s.get("mag") != 2: break
        z = next(z for z in s["zones"] if z["id"] == "well")
        mr, wr = evp.to_room(m, s["mag_w"][:3]), evp.to_room(m, z["w"])
        print("   the magazine is %.0f cm from the well (it is %.0f cm big)" % (evp.dist(s["mag_w"][:3], z["w"]) * 100, z["r"] * 100))
        hand = [hand[k] + 1.6 * (wr[k] - mr[k]) for k in range(3)]; glide(hand, 0.5)   # 1.6: a plain step closed only a third of the gap each time
    time.sleep(1.5)
    s = evp.fresh_state(); print("3 at the well: mag", s.get("mag"), "rack", s.get("rack"), "part game_p", (s.get("part") or {}).get("game_p"))
    kept = (s.get("rack") or {}).get("kept", 0)
    pup("set", "lg=0"); time.sleep(0.6)
    glide([-0.35, 1.25, -0.25], 0.5)
    part, s = zone_room(m, "part"); hand = list(part); glide(hand, 0.8)
    for _ in range(10):   # the drawn hand into the part's zone
        s = evp.fresh_state(); z = next(z for z in s["zones"] if z["id"] == "part")
        if evp.dist(palm_w(s), z["w"]) < z["r"] * 0.35: break
        hr, zr = evp.to_room(m, palm_w(s)), evp.to_room(m, z["w"])
        hand = [hand[k] + 1.6 * (zr[k] - hr[k]) for k in range(3)]; glide(hand, 0.5)
    pup("set", "lg=1"); time.sleep(0.7); pup("set", "lt=1"); time.sleep(0.6)
    s = evp.fresh_state(); print("4 on the part, LG + LT: dock", s.get("dock"), "part p", (s.get("part") or {}).get("p"), "by", (s.get("part") or {}).get("by"), "rack", s.get("rack"))
    g = s["gun_w"]; zw = next(z for z in s["zones"] if z["id"] == "part")["w"]
    d = qrot(g[3:7], [0, 0, -0.03]); z0 = evp.to_room(m, zw); z1 = evp.to_room(m, [zw[i] + d[i] for i in range(3)])
    for n in range(1, 6):   # back along the gun until the part is fully pulled (a slide the game holds back is there already)
        glide([hand[k] + n * (z1[k] - z0[k]) for k in range(3)], 0.4)
        if ((evp.fresh_state().get("part") or {}).get("p") or 0) >= 0.95: break
    s = evp.fresh_state(); print("  pulled back: part p", (s.get("part") or {}).get("p"), "rack", s.get("rack"))
    pup("set", "lt=0"); time.sleep(0.8); pup("set", "lg=0"); time.sleep(1.2)
    s = evp.fresh_state(); pt = s.get("part") or {}
    print("  let go: rack", s.get("rack"), "part p %.2f (the game's own %.2f) by %s" % (pt.get("p", -1), pt.get("game_p", -1), pt.get("by")))
    shut = pt.get("p", 1) < 0.05
    pup("hold", "village"); time.sleep(1.0)
    pup("tap", "rt", "0.3"); time.sleep(1.5)
    pt = (evp.fresh_state().get("part") or {})
    print("  one shot: part p %.2f (the game's own %.2f) by %s" % (pt.get("p", -1), pt.get("game_p", -1), pt.get("by")))
    for l in loaded_lines(n0): print("   log:", l)
    ok = kept > 0 and not (s.get("rack") or {}).get("due", True) and shut
    print("PASS" if ok else "FAIL", "(kept %d, the part shut after the rack: %s)" % (kept, shut))
