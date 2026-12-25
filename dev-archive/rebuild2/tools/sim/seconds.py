"""seconds.py -- RE8-270 (2026-12-25): A SECOND THING IN THREE HOLSTERS, AND THE TWO SPOTS ON THE BACK, by the robot's right hand.
Bombs, mines and a med drink are put in the case first (the throwaway church save; nothing is ever saved).

    python seconds.py hip | shoulder | knife        right hip = pipe bomb, right shoulder = mine, left shoulder = knife (second_items.txt):
        a tap = the main weapon (and puts it away again); an empty hand's hold = the second thing, RG kept down 2 s: it is neither aimed nor thrown; put away by a tap, drawn by a
        hold, put away by a hold; RG and at once a pull out of the spot = the main weapon
    python seconds.py back [picture folder]          RG at the right back spot: the med drink (hurt, then at full health); the left back spot
        by each hand: the map / journal screen comes up and goes away again
Needs Village in play on the OpenXR Simulator (puppet.py run, robot_boot_slot.sh church-lemi, probe.py in) and evp.py run. About a minute each.
"""
import os, sys, time
HERE = os.path.dirname(os.path.abspath(__file__)); sys.path.insert(0, HERE)
import evp, gameshot, playround as T, probe, rackround as R

BOMB, MINE, MED = 1042576120, 3213662355, 1429493426
SPOT = {"shoulder": (0, "mine", MINE), "hip": (1, "pipebomb", BOMB), "knife": (3, "knife", 0)}


def give(item, n):
    t = open(os.path.join(HERE, "q_give.lua"), encoding="utf-8").read().replace("0 --[[ID]]", str(item)).replace("0 --[[COUNT]]", str(n))
    print("      give %d x%d: %s" % (item, n, probe.run(t).strip().split("\n")[-1]))


def count(item): return probe.run('return "N " .. tostring(sdk.get_managed_singleton("app.InventoryManager"):call("get_activeInventory"):call("getTotalStackSize(System.UInt32, System.Boolean, System.Boolean)", %d, false, false))' % item).split("N ")[-1].strip()


def words(n0): return " / ".join(l[:150] for l in T.log_since(n0, "holsters: RG", "holsters: right", "holsters: left", "backspots:", "heal:", "padpress:") if "hand is in" not in l and "hand left" not in l)[:420]


def press(spot, secs):
    """RG held for so long in the spot, let go there; the hand stays"""
    n0 = T.log_len(); T.right(spot); R.pup("set", "rg=1"); time.sleep(secs); R.pup("set", "rg=0"); time.sleep(1.6); return T.name(), words(n0)


def empty_hand(spots):
    """whatever is in the hand goes away: the app's knife command, then the knife's own spot"""
    for i in (3, 2, 1, 0):
        if not T.name(): break
        press(spots[i], 0.12)
        if T.name(): press(spots[i], 0.12)
    T.right(T.HOLD_R); return T.name()


def holster(which):
    i, thing, item = SPOT[which]; spots = T.spots(); spot = spots[i]
    if item and int(float(count(item) or 0)) < 2: give(item, 3)
    T.gun(97158149, 1.5); s = evp.fresh_state(); print("      the spots' second things:", s["holsters"].get("second"), "| in hand", T.name())
    main, w = press(spot, 0.12); print("      a tap: '%s' | %s" % (main, w))
    if main == "": main, w = press(spot, 0.12); print("      again: '%s' | %s" % (main, w))
    is_second = lambda n: ("Throwable" in n or "ri3051" in n) if item else "nife" in n
    T.check(main != "" and (not is_second(main) or not item), "a tap gives the main weapon: '%s'" % main)
    n, w = press(spot, 0.8); T.check(n == "", "with it in the hand a hold there only puts it away (in hand '%s')" % n)   # then the hand is empty: a hold can mean the second
    n0 = T.log_len(); T.right(spot); R.pup("set", "rg=1"); time.sleep(1.4); got = T.name(); ok, how = T.stays(got, 1.6)
    T.check(is_second(got), "a hold gives the second thing (%s): '%s' | %s" % (thing, got, words(n0))); T.check(ok, "RG still down: it stays in the hand: %s" % how)
    R.pup("set", "rg=0"); ok, how = T.stays(got, 1.5); T.check(ok, "RG let go: it stays: %s" % how)
    T.right(T.HOLD_R); ok, how = T.stays(got, 1.0); T.check(ok, "the hand in front again: it stays: %s" % how)
    n, w = press(spot, 0.12); T.check(n == "", "a tap there puts it away (in hand '%s')" % n)
    n, w = press(spot, 0.8); T.check(is_second(n), "a hold draws it again: '%s' | %s" % (n, w)); n, w = press(spot, 0.8); T.check(n == "", "a hold puts it away (in hand '%s')" % n)
    n0 = T.log_len(); T.right(spot); R.pup("set", "rg=1"); time.sleep(0.08); T.right(T.HOLD_R, 0.25); time.sleep(0.4); R.pup("set", "rg=0"); time.sleep(1.2)
    T.check(T.name() == main, "RG and a quick pull: the main weapon '%s' | %s" % (T.name(), words(n0)))


def health(set_to=None):
    return probe.run('local p = sdk.get_managed_singleton("app.PropsManager"):get_field("<Player>k__BackingField"); local c = p:call("getComponent(System.Type)", sdk.typeof("app.PlayerStatus")) or p:call("getComponent(System.Type)", sdk.typeof("app.PlayerHealth")); if c == nil then return "H none" end return "H " .. c:get_type_definition():get_full_name()').split("H ")[-1].strip()


PAUSED = 'return "P " .. string.format("%d", sdk.find_type_definition("app.PauseProxy"):get_field("PauseRequestBits"):get_data(nil))'
def screen(): return probe.run('return "UP " .. tostring(sdk.get_managed_singleton("app.GUIManager"):call("isShowingGUIGroup", 0x2fcffe1c))').split("UP ")[-1].strip()


def back(folder):
    v = [float(x) for x in open(os.path.join(evp.DATA, "backspots.txt")).read().split()[:8]] if os.path.exists(os.path.join(evp.DATA, "backspots.txt")) else [22, -62, -30, 15, -22, -62, -30, 15]
    at = [[v[4 * i] / 100, 1.7 + v[4 * i + 1] / 100, -v[4 * i + 2] / 100] for i in range(2)]
    if int(float(count(MED) or 0)) < 2: give(MED, 2)
    if folder: os.makedirs(folder, exist_ok=True)
    T.gun(97158149, 1.5); a = count(MED); n0 = T.log_len(); T.right(at[0], 0.8); print("      the hand is in:", evp.fresh_state()["holsters"]); R.pup("set", "rg=1"); time.sleep(0.2); R.pup("set", "rg=0"); T.right(T.HOLD_R); time.sleep(6.0)
    print("      right back: meds %s then %s, in hand '%s' | %s" % (a, count(MED), T.name(), words(n0)))
    for hand, key in (("right", "rg"), ("left", "lg")):      # the screen: a map first, then its Files page by itself (journal.cpp); X (the left controller's) shuts it
        n0 = T.log_len(); R.pup("glide", hand, "%.3f,%.3f,%.3f" % tuple(at[1]), "0.8"); time.sleep(1.3); R.pup("set", key + "=1"); time.sleep(0.2); R.pup("set", key + "=0")
        for i in range(8 if folder else 1): time.sleep(0.4); folder and gameshot.grab()[0].save(os.path.join(folder, "by-the-%s-%d.png" % (hand, i)))
        time.sleep(2.0); up = screen(); say = " / ".join(l[:170] for l in T.log_since(n0, "journal:", "backspots:"))
        T.check(up == "true", "the left back spot by the %s hand: the journal is up (%s) | %s" % (hand, up, say)); T.check("Files page is up" in say, "... on its Files page")
        R.pup("hold", "village"); R.pup("tap", "x", "0.12"); time.sleep(2.0); up = screen(); paused = probe.run(PAUSED).split("P ")[-1].strip()
        T.check(up == "false" and paused == "0", "X: it is gone (%s), the game runs on (pause bits %s), in hand '%s'" % (up, paused, T.name()))


if __name__ == "__main__":
    what = sys.argv[1] if len(sys.argv) > 1 else ""
    if what not in ("hip", "shoulder", "knife", "back"): sys.exit(__doc__)
    try: back(sys.argv[2] if len(sys.argv) > 2 else None) if what == "back" else holster(what)
    finally: R.pup("set", "rg=0", "lg=0", "rt=0"); R.pup("hold", "village")
    print("PASS" if not T.bad else "FAIL: %d of the checks" % len(T.bad))
