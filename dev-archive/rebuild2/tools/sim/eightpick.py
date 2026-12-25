"""eightpick.py -- RE8-270 / RE8-246 (2026-12-25): B held and all EIGHT cards taken once, by the way the hand moves.

    python eightpick.py          needs the ring (tablets.txt without a layout line), the robot, evp.py run, Village in play

Four cards are the quick slots (whatever stands in them), four are the bomb, the mine, the knife and the med drink. Each card must light where the ring
has it, and letting B go must put that thing in the hand; the med drink is drunk instead (one less carried) and the weapon in the hand stays.
Also: how many frames a second the game makes with the cards shut and with all eight open.
"""
import os, sys, time
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import evp, playround as P, probe, rackround as R, seconds as S

WAY = [(6, 6), (6, -6), (-6, -6), (-6, 6), (8, 0), (-8, 0), (0, 8), (0, -8)]      # tabletmath.h's ring: the holsters' four, then bomb, mine, knife, med
NAME = ["right shoulder", "right hip", "left hip", "left shoulder", "the bomb", "the mine", "the knife", "the med drink"]
MED = S.MED
bad = []


def check(ok, say):
    print("%s  %s" % ("ok  " if ok else "FAIL", say), flush=True)
    if not ok: bad.append(say)


def hand():
    s = evp.fresh_state(0.3)
    return ((s.get("gunname") if s.get("gun", 0) != 0 or s.get("gunname") else "") or ""), s


def to(a, u): P.right([P.HOLD_R[0] + a / 100, P.HOLD_R[1] + u / 100, P.HOLD_R[2]], 0.3)


def frames(seconds=2.5):
    ask = "return tostring(sdk.call_native_func(sdk.get_native_singleton('via.Application'), sdk.find_type_definition('via.Application'), 'get_FrameCount')) .. ' ' .. tostring(os.clock())"
    a = probe.run(ask).split()[-2:]; time.sleep(seconds); b = probe.run(ask).split()[-2:]
    try: return (float(b[0]) - float(a[0])) / (float(b[1]) - float(a[1]))
    except ValueError: return -1.0


def take(i):
    n0 = P.log_len(); R.pup("set", "b=1"); time.sleep(0.6); to(*WAY[i]); lit = evp.fresh_state(0.35)["tablets"]["lit"]
    R.pup("set", "b=0"); time.sleep(0.4); P.right(P.HOLD_R); time.sleep(1.7)
    return lit, hand()[0], " / ".join(w[:130] for w in P.log_since(n0, "tablets:", "gunpick:", "heal:"))[:300]


def main():
    R.pup("set", "rg=0 b=0 rt=0"); P.right(P.HOLD_R)
    for item, n in ((S.BOMB, 3), (S.MINE, 3), (MED, 2)): S.give(item, n)
    shut = frames(); R.pup("set", "b=1"); time.sleep(0.8); t = evp.fresh_state(0.3)["tablets"]; op = frames(); R.pup("set", "b=0"); time.sleep(1.0)
    print("      frames a second: %.1f with the cards shut, %.1f with them open; layout %s, slots %s" % (shut, op, t.get("layout"), t.get("weapons")))
    check(op <= 0 or shut <= 0 or op > shut * 0.9, "all eight open cost less than a tenth of the frames")
    for i in range(8):
        before = hand()[0]; meds = S.count(MED); lit, have, words = take(i)
        if lit != i: check(False, "%s: its card lit (%s instead)" % (NAME[i], lit)); continue
        if i == 7:
            now = S.count(MED); check(float(now) == float(meds) - 1 and have == before, "%s: %s carried, then %s; in hand '%s' before, '%s' after | %s" % (NAME[i], meds, now, before, have, words)); continue
        if have == "" and before != "": lit, have, words = take(i)      # it was in the hand already, so the first pick put it away
        want = {4: "ri3044", 5: "ri3051", 6: "Knife"}.get(i, "")
        check(have != "" and want in have, "%s: in hand '%s' (before '%s') | %s" % (NAME[i], have, before, words))
    print("PASS" if not bad else "FAIL: %d of the checks" % len(bad))


if __name__ == "__main__": main()
