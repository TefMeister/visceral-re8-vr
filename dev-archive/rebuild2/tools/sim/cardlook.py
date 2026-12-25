"""cardlook.py -- RE8-246 T3 (2026-12-25): DO OUR OWN CARD PICTURES SHOW IN THE GAME? Pictures to look at, one per question.
tablets.txt is changed for the test (the game's flat square, our cards) and put back byte for byte.
    python cardlook.py <picture folder> [cards|glow|why]
  cards (default)  B held: the weapons' own cards, the sheet behind; each lit in turn       (about 30 s)
  glow             the LEMI's card at glow 0, 5 and 25 (the t_lemi_glow files must be in natives/stm/visceral before the start)
  why              only when a card is blank: the game's own picture on our square, our picture on the game's parchment
Needs Village in play on the OpenXR Simulator with models/cards in natives/stm/visceral BEFORE the start and the loose-file loader on.
"""
import os, subprocess, sys, time
HERE = os.path.dirname(os.path.abspath(__file__)); sys.path.insert(0, HERE)
import evp, gameshot, maground as M, playround as T, rackround as R

ART = os.path.join(HERE, "..", "art"); FILE = os.path.join(evp.DATA, "tablets.txt")
PLANE = "vfx/mesh/mesh_primitive/plane.mesh"
SQUARE = {"mesh": PLANE, "mat": "visceral/card_empty.mdf2", "size": "0.12 0.16 1", "turn": "0 0 0", "backmesh": PLANE, "backmat": "visceral/card_sheet.mdf2",
          "backcentre": "0 0 0", "backsize": "0.36 0.476 1", "backturn": "0 0 0", "gap": "16", "flick": "14 0.18", "show": "0", "cardmesh": PLANE}


def write(lines, cards):
    with open(FILE, "w", encoding="utf-8", newline="\n") as f: f.write("\n".join("%s %s" % kv for kv in lines.items()) + "\n" + cards)
    t = os.path.getmtime(FILE) + 1; os.utime(FILE, (t, t))


def ready(secs=20.0, cards=0):
    """waits until every piece asked for stands (stage 3); the pieces' stages as the mod says them"""
    end = time.time() + secs
    while time.time() < end:
        s = evp.fresh_state(0.5)["poolshow"]["stage"]
        if all(v == 3 for v in s[:5]) and sum(v == 3 for v in s[7:31]) >= cards and not any(v in (1, 2) for v in s): break
    return s


def shot(folder, name): gameshot.grab()[0].save(os.path.join(folder, name + ".png")); print("      picture:", name, flush=True)


AT = [0.02, 1.52, -0.42]      # the cards in the middle of the picture (at the usual hold they hang half out of it)
RING = [(0, 8), (6, 6), (8, 0), (6, -6), (0, -8), (-6, -6), (-8, 0), (-6, 6)]      # once round from the top, as a clock goes (RE8-270: eight cards)


def held(folder, name, ways=()):
    T.right(AT); R.pup("set", "b=1"); time.sleep(0.8); shot(folder, name)
    for i, (a, u) in enumerate(ways):
        T.right([AT[0] + a / 100, AT[1] + u / 100, AT[2]], 0.3); lit = evp.fresh_state(0.3)["tablets"]; shot(folder, "%s-lit-%d" % (name, i)); print("      the hand %+d / %+d cm: %s" % (a, u, {k: lit[k] for k in lit if k in ("lit", "pick", "over", "card")}))
    T.right(AT)
    T.right(T.HOLD_R); R.pup("set", "b=0"); time.sleep(0.6)


if __name__ == "__main__":
    folder, what = sys.argv[1], sys.argv[2] if len(sys.argv) > 2 else "cards"
    os.makedirs(folder, exist_ok=True); old = open(FILE, "rb").read()
    cards = subprocess.run([sys.executable, "-B", os.path.join(ART, "card_pictures.py"), ART, "--lines"], capture_output=True, text=True).stdout
    T.gun(97158149); n0 = T.log_len()
    try:
        if what == "cards":
            write(SQUARE, cards); s = ready(cards=sum(1 for w in evp.fresh_state()["tablets"].get("weapons", []) if w) or 2); print("stages:", s)
            T.check(all(v == 3 for v in s[:5]), "the sheet and the four plain cards stand"); T.check(sum(v == 3 for v in s[7:31]) >= 2, "%d weapon card(s) and %d number piece(s) stand" % (sum(v == 3 for v in s[7:31]), sum(v == 3 for v in s[31:])))
            held(folder, "cards", RING)
        elif what == "glow":
            for g in ("glow0", "glow5", "glow25"): write(dict(SQUARE, mat="visceral/t_lemi_%s.mdf2" % g), ""); ready(9.0); held(folder, g)
        else:
            write(dict(SQUARE, mat="visceral/t_plane_gamepic.mdf2"), ""); ready(9.0); held(folder, "why-the-games-picture-on-our-square")
            keep = dict(l.split(" ", 1) for l in old.decode("utf-8").replace("\r", "").split("\n") if l and l[0] != "#")
            write(dict(keep, mat="visceral/t_memo_ourpic.mdf2"), ""); ready(9.0); held(folder, "why-our-picture-on-the-games-parchment")
        for l in T.log_since(n0, "poolshow:", "cardnums:")[-18:]: print("      log: " + l[:170])
    finally:
        R.pup("set", "b=0"); open(FILE, "wb").write(old); print("tablets.txt back:", open(FILE, "rb").read() == old)
    print("PASS (now look at the pictures)" if not T.bad else "FAIL: %d of the checks" % len(T.bad))
