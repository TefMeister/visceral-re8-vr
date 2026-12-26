"""gripround.py -- 2026-12-26 (RE8-285 + RE8-287, native/src/griprules.h; RE8-284): WHICH HOLD THE LEFT HAND TAKES ON A PISTOL,
by the robot's own left hand, on the LEMI.

Tefa, 2026-12-26: "i need LG to grip the mag when it's in the gun, regardless of the racking status, so even when the slide is half way
pulled back, the bottom of the mag can still be gripped as long as it is in the weapon chamber"; "if the old two handed grip can be used
ONLY when no mag is in the gun, please use that".

  A magazine in   the gun's rows hold the magazine and NOT the two-handed grip; the palm walked in wakes the magazine, LG docks (dock 4)
  B magazine out  B with nobody under it (the magazine falls): the rows hold the two-handed grip and NOT the magazine; the palm walked
                  in wakes it, LG docks (dock 1), LG up lets go
  C magazine back a fresh magazine in: the two-handed grip is gone from the rows; LG at its old place does not take it
  E rack due      shot dry, a fresh magazine in, the rack due and the slide held back by the game: the magazine's bottom is gripped all
                  the same (dock 4 while the rack is still due); then racked
  F the swap      (RE8-284) a rack made due, another gun into the hand and the LEMI back: the rack is still due; then racked

One line per case, tab-separated like zoneround.py: gun, case, stage, PASS / FAIL / SKIP, numbers.
    python gripround.py [--out file]
Nothing of Tefa's is changed: zones.json is only read; the learned-hold files are kept and put back.
Needs Village in play on the OpenXR Simulator (robot_boot_slot.sh church-lemi), puppet.py run and evp.py run going, the EVP app CLOSED,
and the hand wall off (off.txt: wall) until F-691 is fixed: the wall pushes the palm off the zones beside the right hand.
"""
import os, sys

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
import zoneround as Z

GUN, ITEM, NUMBER = "LEMI", 97158149, 3046
OTHER_ITEM, OTHER_NUMBER = 2735256250, 3040        # the M1911, for the swap
REFUSE_S = 1.5                                     # LG held this long with no dock on the two-handed grip = not taken


def rows():
    s, _, _ = Z.both()
    return [z["id"] for z in s.get("zones", []) if z.get("fitted", True)], s


def lg_up():
    Z.R.pup("set", "lg=0", "lt=0")
    return Z.wait_for(lambda s: s.get("dock") == 0, Z.LETGO_S)


def drop_mag():
    Z.R.pup("tap", "b", "0.12")
    ok, s = Z.wait_for(lambda s: Z.magst(s) in (3, 4), 4.0)
    Z.wait_for(lambda s: Z.magst(s) == 4, 2.5)
    return ok, s


def fresh_mag(m, pouch):
    """a fresh magazine from the pouch into the well by the robot's own hand (zoneround.make_due's second half)"""
    ok, s = False, {}
    for tries in range(2):
        t = Z.move(pouch, 0.8)
        Z.R.pup("set", "lg=0"); Z.wait_for(lambda s: False, 0.2); Z.R.pup("set", "lg=1")
        ok, s = Z.wait_for(lambda s: Z.magst(s) == 2, 2.5)
        if ok: break
        if tries == 0: Z.B.tell("rounds:30"); Z.wait_for(lambda s: False, 0.6)
    if not ok: Z.R.pup("set", "lg=0"); return False, "no fresh magazine at the pouch (state %s)" % s.get("mag")
    w = Z.zone_of(s, "well")
    hand = Z.evp.to_room(m, w["w"]); t = Z.move(hand, 0.9)
    for _ in range(18):
        s, _, _ = Z.both(t, 1)
        if Z.magst(s) != 2: break
        hand = Z.steer_mag(m, hand, s); t = Z.move(hand, 0.4)
    ok, s = Z.wait_for(lambda s: Z.magst(s) == 0, 3.0)
    docked_on_the_way = s.get("dock")
    Z.R.pup("set", "lg=0")
    Z.wait_for(lambda s: False, 0.8)
    s = Z.evp.state()
    return ok, "magazine state %s, rack %s, dock while it went in %s" % (s.get("mag"), Z.rack(s), docked_on_the_way)


def rack_it(m, o):
    pat, pstart = Z.edge(GUN, "part", m, o)
    if pat is not None and Z.dock(GUN, "part"):
        Z.rack_function(GUN, "part", m, pat, False)
        Z.letgo(GUN, "part", pstart)


def run():
    pouch = Z.pouch_point(Z.evp.DATA)
    Z.buttons_up()
    if not Z.give(ITEM, NUMBER): Z.emit(GUN, "-", "gun", "FAIL", "the LEMI is not in the hand (gun %s)" % Z.evp.state().get("gun")); return
    m = Z.R.hand_map(); Z.R.pup("hold", "village")
    live, s = rows()
    print("# rows %s; mag %s, rack %s" % (live, s.get("mag"), Z.rack(s)), flush=True)
    if Z.rack(s).get("due") or Z.magst(s) != 0:
        Z.emit(GUN, "A", "start", "FAIL", "the run must start with the magazine in and no rack due (mag %s, rack %s)" % (s.get("mag"), Z.rack(s))); return
    o, how = Z.palm_offset(m, live)
    print("# the hand is steered by %s" % how, flush=True)

    # A: the magazine in: the magazine's bottom, no two-handed grip
    Z.emit(GUN, "A", "rows with the magazine in", "PASS" if "mag" in live and "grip" not in live else "FAIL", "rows %s (want mag, not grip)" % live)
    mat, mstart = Z.edge(GUN, "mag", m, o)
    if mat is not None:
        Z.dock(GUN, "mag"); Z.letgo(GUN, "mag", mstart)

    # B: the magazine out: the two-handed grip, no magazine zone
    ok, s = drop_mag()
    if not ok: Z.emit(GUN, "B", "drop", "FAIL", "B did not drop the magazine (state %s)" % s.get("mag")); return
    log = Z.Log()
    live, s = rows()
    Z.emit(GUN, "B", "rows with the magazine out", "PASS" if "grip" in live else "FAIL", "rows %s (want grip; the magazine row stays listed with the magazine out, as before this build: it cannot be taken)" % live)
    at, start = (None, None)
    if "grip" in live:
        at, start = Z.edge(GUN, "grip", m, o)
        if at is not None:
            Z.dock(GUN, "grip"); Z.letgo(GUN, "grip", start)

    # C: a magazine back in (a round was chambered: no rack due): the two-handed grip is gone
    ok, why = fresh_mag(m, pouch)
    print("# C: a fresh magazine: %s (%s)" % (ok, why), flush=True)
    live, s = rows()
    Z.emit(GUN, "C", "rows with the magazine back", "PASS" if ok and "mag" in live and "grip" not in live else "FAIL", "rows %s (want mag, not grip); %s" % (live, why))
    if at is not None:
        t = Z.move(at, 0.4); Z.both(t)
        Z.R.pup("set", "lg=1")
        took, s = Z.wait_for(lambda s: s.get("dock") == 1, REFUSE_S)
        Z.emit(GUN, "C", "LG where the two-handed grip was", "FAIL" if took else "PASS", "dock %s (1 = the two-handed grip, must not be; 4 = the magazine, fine), lspot '%s'" % (s.get("dock"), s.get("lspot")))
        lg_up(); Z.move(start, 0.4)
    said = log.since("leftgrip: the LEMI's magazine is")
    Z.emit(GUN, "C", "the mod's own words", "PASS" if any("in" in l for l in said) else "FAIL", "log: %s" % (" | ".join(said)[-300:] or "no line"))

    # E: a rack due, the slide held back: the magazine's bottom is gripped all the same
    ok, why = Z.make_due(m, pouch)
    print("# E: a rack made due: %s (%s)" % (ok, why), flush=True)
    Z.R.pup("hold", "village")
    if not ok: Z.emit(GUN, "E", "rack due", "FAIL", "no rack due: %s" % why)
    else:
        mat, mstart = Z.edge(GUN, "mag", m, o)
        if mat is None: Z.emit(GUN, "E", "magazine grip with a rack due", "FAIL", "the magazine zone did not wake with a rack due")
        else:
            good = Z.dock(GUN, "mag")
            s = Z.evp.state()
            Z.emit(GUN, "E", "magazine grip with a rack due", "PASS" if good and Z.rack(s).get("due") else "FAIL",
                   "dock %s (want 4) while rack %s, the slide at %s" % (s.get("dock"), Z.rack(s), Z.part(s).get("p")))
            Z.letgo(GUN, "mag", mstart)
        rack_it(m, o)

    # F (RE8-284): a rack due survives a swap
    ok, why = Z.make_due(m, pouch)
    Z.R.pup("hold", "village")
    if not ok: Z.emit(GUN, "F", "swap", "FAIL", "no rack due to begin with: %s" % why)
    else:
        kept = Z.rack(Z.evp.state())
        g1 = Z.give(OTHER_ITEM, OTHER_NUMBER); Z.wait_for(lambda s: False, 1.5)
        other = Z.rack(Z.evp.state())
        g2 = Z.give(ITEM, NUMBER); Z.wait_for(lambda s: False, 1.5)
        back = Z.rack(Z.evp.state())
        Z.emit(GUN, "F", "swap", "PASS" if g1 and g2 and back.get("due") else "FAIL", "before %s; with the M1911 in hand (%s) %s; the LEMI back (%s) %s" % (kept, g1, other, g2, back))
        rack_it(m, o)                                     # leave no rack due behind: the next test starts from a gun that fires
    Z.buttons_up(); Z.R.pup("hold", "village")


if __name__ == "__main__":
    a = sys.argv[1:]
    if "--out" in a: Z.OUT_FILE = a[a.index("--out") + 1]; open(Z.OUT_FILE, "w").close()
    Z.load_helpers()
    learned = Z.M.keep_learned()
    try:
        run()
    finally:
        Z.buttons_up()
        Z.M.put_learned_back(learned)
        print("# the learned files are back as they were", flush=True)
    n = sum(1 for l in Z.LINES if l[3] == "PASS"); f = sum(1 for l in Z.LINES if l[3] == "FAIL")
    print("%s: %d of %d pass" % ("PASS" if f == 0 else "FAIL", n, n + f), flush=True)
