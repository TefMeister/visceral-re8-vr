"""secondgun.py -- RE8-273 (2026-12-30): THE SPARE HANDGUN, by the robot's left hand. About a minute.
    python secondgun.py [picture folder]
The M1911 is given to the case and never drawn; then, with the LEMI in the right hand:
  which    the mod names the M1911 as the spare (the LEMI is in the hand and on its holster's slot)
  out      LG in the left back spot: it is drawn, sits in the left hand and nowhere near the right one
  points   both hands held as each other's mirror: the two barrels are each other's mirror too (the mirrored mounting)
  stays    another gun into the right hand and the LEMI again: the spare is still in the left hand
  back     LG in the spot again: it is gone from the hand
  taken    out once more, and the right hand asks for the same gun: it moves there, the mod says the spare is gone, no second copy is left
Needs Village in play on the OpenXR Simulator (puppet.py run, robot_boot_slot.sh church-lemi, probe.py in) and evp.py run; the app closed.
"""
import math, os, sys, time
HERE = os.path.dirname(os.path.abspath(__file__)); sys.path.insert(0, HERE)
import evp, maground as M, playround as P, probe, puppet, rackround as R

LEMI, M1911, M1897 = 97158149, 2735256250, 2838037082
SPOT = [-22, -62, -30]
MAP = None      # the room in the game world, measured before the spare comes out (rackround.hand_map)
NEAR_CM, FAR_CM, SAME_WAY_DEG = 20.0, 25.0, 12.0

def ask(name): return probe.run(open(os.path.join(HERE, name), encoding="utf-8").read())
def guns():
    out = {}
    for l in ask("q_two_guns.lua").split("\n"):
        w = l.strip().split("|")
        if len(w) > 1 and w[0] in ("LEMI", "M1911"): out[w[0]] = dict(x.split("=", 1) for x in w[1:])
    return out
def drawn_cm():
    """how far the M1911 is from the left hand as the frame is DRAWN: the shotgun's body motion carries the hand's weapon joint away and the mod puts it back before the drawing"""
    ask("q_wep_when.lua"); time.sleep(0.4); l = [x for x in ask("q_wep_when.lua").split("\n") if x.startswith("LockScene post")]
    return float(l[-1].split("the gun ")[1].split(" ")[0]) if l else -1.0
def reslot(item, spot=2032792067):
    """a gun a check took out of its holster goes back into it (the right shoulder unless said): the next check counts on it (2026-12-30: spareaside met the LEMI still in the hand)"""
    return probe.run(open(os.path.join(HERE, "q_slot.lua"), encoding="utf-8").read().replace("0 --[[ID]]", str(item)).replace("2032792067 --[[HASH]]", str(spot))).strip().split("\n")[-1]
def unslot(item): return probe.run(open(os.path.join(HERE, "q_unslot.lua"), encoding="utf-8").read().replace("0 --[[ID]]", str(item))).strip().split("\n")[-1]
def spare(): return evp.fresh_state().get("spare") or {}
def spot():
    f = os.path.join(evp.DATA, "backspots.txt"); v = [float(x) for x in open(f).read().split()[4:7]] if os.path.exists(f) else SPOT
    return [v[0] / 100, 1.7 + v[1] / 100, -v[2] / 100]
def press():
    n0 = P.log_len(); R.glide(spot(), 0.8); R.pup("set", "lg=1"); time.sleep(0.2); R.pup("set", "lg=0"); time.sleep(0.8)
    return " / ".join(l[:170] for l in P.log_since(n0, "spare:", "backspots: LG"))
def mirrored_hold():
    """the left hand where the right one is held, across the middle, its wrist turned the other way"""
    x, y, z, yaw, pitch = puppet.hold_for("village")["right"]
    R.pup("glide", "left", "%.3f,%.3f,%.3f" % (-x - 0.12, y, z), "0.6"); time.sleep(0.9); R.pup("set", "left=%.3f,%.3f,%.3f,%.1f,%.1f" % (-x - 0.12, y, z, -yaw, pitch)); time.sleep(1.0)
def vec(t): return [float(x) for x in t.split(",")]
def apart_deg(a, b): return math.degrees(math.acos(max(-1.0, min(1.0, sum(x * y for x, y in zip(a, b))))))
def picture(folder, name):
    if not folder: return
    import gameshot
    os.makedirs(folder, exist_ok=True); gameshot.grab()[0].save(os.path.join(folder, name + ".png"))

def main(folder):
    if guns().get("M1911", {}).get("carried") != "yes": print("      the M1911 given, not drawn: " + probe.run(open(os.path.join(HERE, "q_give.lua"), encoding="utf-8").read().replace("0 --[[ID]]", str(M1911)).replace("0 --[[COUNT]]", "1")).strip().split("\n")[-1])
    print("      the M1911 out of its holster: " + unslot(M1911)); time.sleep(0.6)
    if not P.gun(LEMI, 2.0): return
    if spare().get("out"): press()
    g, s = guns(), spare(); print("      before: M1911 %s" % g.get("M1911"))
    if not P.check(s.get("gun") == "M1911", "which: the spare is the %s" % (s.get("gun") or "nothing")): return
    global MAP; MAP = R.hand_map(); said = press(); s = spare(); mirrored_hold(); g = guns(); m = g["M1911"]
    P.check(s.get("out") is True and m["draw"] == "true", "out: by the mod's word %s, drawn %s (drawn before: once=%s) | %s" % (s.get("out"), m["draw"], m["once"], said))
    P.check(float(m["left_cm"]) < NEAR_CM and float(m["right_cm"]) > FAR_CM - 10, "out: %s cm from the left hand, %s from the right" % (m["left_cm"], m["right_cm"])); picture(folder, "out")
    o = evp.to_room(MAP, [0, 0, 0]); here = lambda d: [x - y for x, y in zip(evp.to_room(MAP, vec(d)), o)]; l, r = here(m["dir"]), here(g["LEMI"]["dir"])
    a = apart_deg(l, [-r[0], r[1], r[2]]); P.check(a < SAME_WAY_DEG, "points: the left barrel is %.1f degrees off the right one's mirror (left %s, right %s; the same way apart: %.1f)" % (a, ["%.2f" % x for x in l], ["%.2f" % x for x in r], apart_deg(l, r)))
    d = evp.load(); M.say(cmd="gun:%d" % M1897, cmd_seq=int(d.get("cmd_seq", 0)) + 1); time.sleep(4.0); there = evp.fresh_state().get("gunname"); mid = guns()["M1911"]; far = drawn_cm()
    d = evp.load(); M.say(cmd="gun:%d" % LEMI, cmd_seq=int(d.get("cmd_seq", 0)) + 1); time.sleep(4.0); m = guns()["M1911"]
    P.check(spare().get("out") is True and mid["draw"] == m["draw"] == "true" and 0 <= far < NEAR_CM and float(m["left_cm"]) < NEAR_CM, "stays: with the %s in the right hand %s cm from the left hand, with the LEMI again %s cm" % (there, "%.1f" % far, m["left_cm"]))
    said = press(); m = guns()["M1911"]; P.check(spare().get("out") is False and (m["draw"] == "false" or float(m["left_cm"]) > 100), "back: out %s, drawn %s | %s" % (spare().get("out"), m["draw"], said)); picture(folder, "back")
    press(); mirrored_hold(); n0 = P.log_len(); d = evp.load(); M.say(cmd="gun:%d" % M1911, cmd_seq=int(d.get("cmd_seq", 0)) + 1); time.sleep(4.0); m = guns()["M1911"]
    P.check(evp.fresh_state().get("gunname") == "M1911" and spare().get("out") is False and float(m["right_cm"]) < NEAR_CM and float(m["left_cm"]) > FAR_CM - 10, "taken: in the right hand '%s', the spare is out: %s, %s cm from the right hand | %s"
            % (evp.fresh_state().get("gunname"), spare().get("out"), m["right_cm"], " / ".join(l[:150] for l in P.log_since(n0, "spare:"))))
    print("      and now the spare holster holds: %s" % (spare().get("gun") or "nothing (the LEMI is on its holster)")); P.gun(LEMI, 2.0)

if __name__ == "__main__":
    try: main(sys.argv[1] if len(sys.argv) > 1 else None)
    finally: R.pup("set", "lg=0"); R.pup("hold", "village")
    print("PASS" if not P.bad else "FAIL: %d of the checks" % len(P.bad)); sys.exit(1 if P.bad else 0)
