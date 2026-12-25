"""breechround.py -- RE8-224 (2026-12-25): THE GUNS THAT OPEN TO LOAD, loaded by the robot's own two hands.
The gun named is put in the hand and given rounds (the test-only command "rounds:<n>"). Then, each step PASS or FAIL:
  handcannon  the left hand on the drum (LG), LT + 7 cm out to the left: open. Muzzle up: the spent cases fall out. The pouch
              (LG): as many rounds as empty chambers. Back to the drum with LG held: the hand docks; one LT = one round. LT with
              none left: shut.
  gm79        right B: the latch. LG + LT on the front grip, the hand 15 cm down: open. LG at the chamber end + LT, 12 cm back:
              the case is out; LG let go: gone. A grenade from the pouch to the chamber end: in. LG + LT on the front grip, up: shut.
  wolfsbane   right B: the cover. LG: the left hand has the gun. RG at the pouch; RG held to the cover: docked. RT: one in; RT
              again: refused; LT: the drum turns; until none is left: the cover shut, the gun back on the right hand.
    python breechround.py handcannon|gm79|wolfsbane [picture folder]
Exit: 0 = every step passed. Needs Village in play on the OpenXR Simulator (puppet.py run, robot_boot_slot.sh) and evp.py run;
the app closed. Tefa's learned-hold files are kept and put back (F-507).
"""
import atexit, json, os, sys, time
HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
import evp, maground as M, rackround as R, pumpround as P

GUNS = {"handcannon": (634755339, 3116), "gm79": (2576167331, 3023), "wolfsbane": (331140406, 3008)}
POUCH = [-0.20, 1.08, -0.02]          # the ammo pouch's spot on the left hip, as the other tests have it
results, OUT = [], None

def cmd(): return json.load(open(os.path.join(HERE, "puppet_cmd.json")))
def br(s=None): return (s or evp.fresh_state()).get("breech") or {}
def check(name, ok, seen):
    results.append((name, bool(ok))); print("%s  %-46s %s" % ("PASS" if ok else "FAIL", name, seen))
    if OUT:
        try:
            import gameshot; img, _ = gameshot.grab(); img.save(os.path.join(OUT, "%02d-%s.png" % (len(results), name.replace(" ", "-")[:40])))
        except Exception as e: print("      no picture:", e)
    return ok
def short(b): return {k: b.get(k) for k in ("open", "k", "phase", "latch", "hand", "rounds", "docked", "loaded", "carried", "emptied", "cases", "chambers") if k in b}
def tell(text): M.say(cmd=text, cmd_seq=int(evp.load().get("cmd_seq", 0)) + 1, puppet=0, lg=0, zone="", pose=None)
def right_glide(room, s=0.8): R.pup("glide", "right", "%.4f,%.4f,%.4f" % tuple(room), str(s)); time.sleep(s + 0.5)

def onto(m, row, side="lhand_w", glide=R.glide, near=0.5, tries=10):
    """that hand steered into the middle of a zone; the room place it ended at"""
    zr, s = R.zone_room(m, row)
    if zr is None: return None
    hand = list(zr); glide(hand)
    for _ in range(tries):
        s = evp.fresh_state(); z = next((z for z in s["zones"] if z["id"] == row), None)
        if z is None or evp.dist(s[side][:3], z["w"]) < z["r"] * near: break
        a, b = evp.to_room(m, s[side][:3]), evp.to_room(m, z["w"])
        hand = [hand[k] + 1.2 * (b[k] - a[k]) for k in range(3)]; glide(hand, 0.4)
    return hand

def gun_way(m, local):
    """a step along the gun's own axes (x its left, y up, z the muzzle's way), in the room"""
    g = evp.fresh_state()["gun_w"]; d = R.qrot(g[3:7], local)
    a, b = evp.to_room(m, g[:3]), evp.to_room(m, [g[i] + d[i] for i in range(3)])
    return [b[i] - a[i] for i in range(3)]
def plus(a, b): return [a[i] + b[i] for i in range(3)]

def pouch_rounds(side="left"):
    """to the pouch with nothing held, the grip pressed there"""
    (R.glide if side == "left" else right_glide)(POUCH, 0.9)
    R.pup("set", "lg=1" if side == "left" else "rg=1"); time.sleep(0.9)
    return br()

def handcannon(m):
    hand = onto(m, "part")
    if not check("a zone on the drum", hand is not None, [z["id"] for z in evp.fresh_state().get("zones", [])]): return
    R.pup("set", "lg=1"); time.sleep(0.8)
    s = evp.fresh_state(); check("LG takes the drum", s.get("dock") in (2, "slide", "part"), "dock %s" % s.get("dock"))
    R.pup("set", "lt=1"); time.sleep(0.3); R.glide(plus(hand, gun_way(m, [0.07, 0, 0])), 0.6)
    b = br(); check("LT and out to the left: open", b.get("open") and b.get("k", 0) > 0.95, short(b))
    R.pup("set", "lt=0"); time.sleep(0.3); R.pup("set", "lg=0"); time.sleep(0.5)
    r = cmd()["right"]; R.pup("set", "right=%s" % ",".join("%.4f" % x for x in r[:4] + [r[4] + 45])); time.sleep(1.0)
    up = R.qrot(evp.fresh_state()["gun_w"][3:7], [0, 0, 1])[1]
    if up < 0.5: R.pup("set", "right=%s" % ",".join("%.4f" % x for x in r[:4] + [r[4] - 45])); time.sleep(1.0)   # the other way is up
    b = br(); check("muzzle up: the cases fall", b.get("cases") == 0 and b.get("emptied", 0) > 0, short(b))
    R.pup("set", "right=%s" % ",".join("%.4f" % x for x in r)); time.sleep(0.6)
    b = pouch_rounds(); want, had = min(b.get("emptied", 0), b.get("carried", 0)), b.get("loaded", 0)
    check("LG at the pouch: the rounds", b.get("hand") == "rounds" and b.get("rounds") == want > 0, short(b))
    hand = onto(m, "part"); time.sleep(0.6)
    s = evp.fresh_state(); check("the hand docks with the rounds", s.get("dock") in (2, "slide", "part"), "dock %s %s" % (s.get("dock"), short(br(s))))
    for _ in range(want): R.pup("tap", "lt", "0.15"); time.sleep(0.45)
    b = br(); check("one LT, one round", b.get("loaded") == had + want and b.get("rounds") == 0 and b.get("open"), short(b))
    R.pup("tap", "lt", "0.15"); time.sleep(0.6)
    b = br(); check("LT with none left: shut", not b.get("open") and b.get("k", 1) < 0.02, short(b))
    R.pup("set", "lg=0")

def gm79(m):
    R.pup("tap", "b", "0.12"); time.sleep(0.6)
    b = br(); check("right B: the latch", b.get("latch"), short(b))
    hand = onto(m, "grip")
    if not check("a zone on the front grip", hand is not None, [z["id"] for z in evp.fresh_state().get("zones", [])]): return
    R.pup("set", "lg=1"); time.sleep(0.6); R.pup("set", "lt=1"); time.sleep(0.3)
    low = plus(hand, [0, -0.15, 0]); R.glide(low, 0.7)
    b = br(); check("LG + LT and down: open", b.get("open"), short(b))
    R.pup("set", "lt=0"); time.sleep(0.3); R.pup("set", "lg=0"); time.sleep(0.5)
    had = b.get("loaded", 0)
    end = onto(m, "well", near=0.35); R.pup("set", "lg=1"); time.sleep(0.5)
    b = br(); check("LG at the chamber: fingers on the case", b.get("hand") == "pull", short(b))
    R.pup("set", "lt=1"); time.sleep(0.3); R.glide(plus(end, gun_way(m, [0, 0, -0.13])), 0.7)
    b = br(); check("LT and back: it is out", b.get("hand") == ("rounds" if had else "case") and b.get("emptied") == 1, short(b))
    R.pup("set", "lt=0"); time.sleep(0.2); R.pup("set", "lg=0"); time.sleep(0.8)
    b = br(); check("LG let go: the hand is empty", b.get("hand") == "empty", short(b))
    b = pouch_rounds(); check("LG at the pouch: one grenade", b.get("rounds") == 1, short(b))
    onto(m, "well", near=0.35); time.sleep(0.9)
    b = br(); check("to the chamber: it goes in", b.get("loaded") == 1 and b.get("hand") == "empty", short(b))
    R.pup("set", "lg=0"); time.sleep(0.4); hand = onto(m, "grip"); R.pup("set", "lg=1"); time.sleep(0.6); R.pup("set", "lt=1"); time.sleep(0.3)
    R.glide(plus(hand, [0, 0.20, 0]), 0.8); time.sleep(0.4)
    b = br(); check("LG + LT and up: shut, the latch too", not b.get("open") and b.get("k", 1) < 0.02 and not b.get("latch"), short(b))
    R.pup("set", "lt=0"); time.sleep(0.2); R.pup("set", "lg=0")

def wolfsbane(m):
    R.pup("tap", "b", "0.12"); time.sleep(0.7)
    b = br(); check("right B: the cover", b.get("open") and b.get("k", 0) > 0.95, short(b))
    home = list(cmd()["right"]); R.glide([-0.10, 1.35, -0.35]); g0 = evp.fresh_state()["gun_w"][:3]
    R.pup("set", "lg=1"); time.sleep(0.6)
    s = evp.fresh_state(); b = br(s)
    check("LG: the left hand has the gun, it does not jump", b.get("phase") == "held" and evp.dist(s["gun_w"][:3], g0) < 0.02, "%.1f cm %s" % (evp.dist(s["gun_w"][:3], g0) * 100, short(b)))
    had = b.get("loaded", 0); b = pouch_rounds("right"); n = b.get("rounds", 0)
    check("RG at the pouch: the rounds", n > 0, short(b))
    onto(m, "well", "rhand_w", right_glide, near=0.8); time.sleep(0.4)
    b = br(); check("RG held to the cover: docked", b.get("docked"), "%.1f cm %s" % (b.get("well_d", -1) * 100, short(b)))
    R.pup("tap", "rt", "0.15"); time.sleep(0.5); b = br(); check("RT: one in", b.get("loaded") == had + 1 and (b.get("need_turn") or n == 1), short(b))
    if n > 1:
        R.pup("tap", "rt", "0.15"); time.sleep(0.5); b = br(); check("RT again: refused", b.get("loaded") == had + 1, short(b))
        for _ in range(n - 1):
            R.pup("tap", "lt", "0.15"); time.sleep(0.35); R.pup("tap", "rt", "0.15"); time.sleep(0.45)
    time.sleep(1.2); R.pup("set", "rg=0"); R.pup("glide", "right", "%.4f,%.4f,%.4f" % tuple(home[:3]), "0.6"); time.sleep(1.2)
    s = evp.fresh_state(); b = br(s)
    check("the last one in: shut, back on the right hand", b.get("loaded") == had + n and not b.get("open") and b.get("phase") == "off", short(b))
    check("the gun is where it began", evp.dist(s["gun_w"][:3], g0) < 0.03, "%.1f cm" % (evp.dist(s["gun_w"][:3], g0) * 100))
    R.pup("set", "lg=0")

if __name__ == "__main__":
    name = (sys.argv[1] if len(sys.argv) > 1 else "").lower()
    if name not in GUNS: sys.exit(__doc__)
    atexit.register(M.put_learned_back, M.keep_learned())
    OUT = sys.argv[2] if len(sys.argv) > 2 else None
    if OUT: os.makedirs(OUT, exist_ok=True)
    n0 = sum(1 for _ in open(R.LOG, "rb"))
    R.pup("set", "lg=0", "rg=0", "lt=0", "rt=0"); tell("gun:%d" % GUNS[name][0]); R.pup("hold", "village"); time.sleep(6)
    tell("rounds:12"); time.sleep(1.0)
    m = R.hand_map(); R.pup("hold", "village"); time.sleep(1.5)
    s = evp.fresh_state(); b = br(s); print("gun", s.get("gun"), "zones", [z["id"] for z in s.get("zones", [])], short(b))
    if check("the gun is in the hand, its parts found", s.get("gun") == GUNS[name][1] and b.get("found"), "gun %s" % s.get("gun")):
        if b.get("carried", 0) < 1: print("      NO rounds carried: the loading steps cannot pass (look for 'rounds:' in the log)")
        {"handcannon": handcannon, "gm79": gm79, "wolfsbane": wolfsbane}[name](m)
    R.pup("set", "lg=0", "rg=0", "lt=0", "rt=0"); R.pup("hold", "village"); time.sleep(1.0)
    for l in P.lines(n0, " breech:", "gateload:", "gunrounds:", "joint writer: breech", "puppet: rounds"): print("   log:", l)
    good = sum(1 for _, ok in results if ok)
    print("%s %s: %d of %d pass" % ("PASS" if good == len(results) else "FAIL", name, good, len(results)))
    sys.exit(0 if good == len(results) else 1)
