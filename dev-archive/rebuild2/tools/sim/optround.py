"""optround.py -- RE8-234 / RE8-359: the VR options screen by the robot's own hands, about a minute and a half:
    python optround.py [folder] [play] [rows] [pause] [bare]      no names = all four; pictures go into the folder
  play    the test line in tablets.txt opens it in play: are all pieces made, does it stand where the head looks; the sticks walk the list and the
          rows; the game gets neither stick nor button (Ethan's place against a control push with the screen shut); B shuts it and drops no magazine
  rows    every setting one step up or down and back: its file says the new number, every other byte stands, and THE PART'S OWN LOG LINE follows
  pause   the menu button, then Y: the screen over the pause menu; B: back in the pause menu; X: back in play
  bare    RE8-359: bare hands, the knife, a pipe bomb: raw with their switch off, smoothed with it on (the plugin's words and the script's)
Needs Village in play on the OpenXR Simulator (puppet.py run, robot_boot_slot.sh church-lemi) and evp.py run; the app closed.
Every settings file it changes is put back byte for byte (it says so).
"""
import math, os, re, sys, time
sys.dont_write_bytecode = True
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
sys.path.insert(0, os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "art"))
import evp, gameshot, playround as P, puppet, rackround as R
import options_pictures as O

NAMES = ("play", "rows", "pause", "bare")
FILES = {"SMOOTH": "smooth.txt", "RUMBLE": "rumble.txt", "LIGHT": "steadylight.txt"}
KNIFE, BOMB, LEMI = 2292458104, 1042576120, 97158149
WHERE = {}
_, PAGES, ROWS = O.table()
for r, m in zip(ROWS, re.finditer(r'^\s*\{\d+, Kind::\w+, File::(\w+), "([^"]*)"', open(O.TABLE, encoding="utf-8").read(), re.M)): r["file"], r["word"] = FILES[m.group(1)], m.group(2)


def path(name): return os.path.join(evp.DATA, name)
def st(): return evp.fresh_state(0.1)["options"]
def bytes_of(name): return open(path(name), "rb").read() if os.path.exists(path(name)) else None
def shot(name):
    if WHERE: gameshot.grab()[0].save(os.path.join(WHERE["folder"], name + ".png"))


def until(what, secs):
    end = time.time() + secs
    while time.time() < end:
        if what(): return True
        time.sleep(0.1)
    return False


def push(stick, x, y):
    """one step of the stick. 2026-12-31 (RT-127): by two puppet.py programs the let-go came over 0.6 s late on a busy PC, and the screen rightly stepped on
    by itself (optionsmath.h HOLD_S 0.40): 5 -> 8 for one push. Now from in here, and a hold that was too long all the same is SAID, not blamed on the screen"""
    d = puppet.load(); d[stick] = [float(x), float(y)]; puppet.save(d); t0 = time.time(); time.sleep(0.15)
    d = puppet.load(); d[stick] = [0.0, 0.0]; puppet.save(d); held = time.time() - t0; time.sleep(0.25)
    if held > 0.33: print("      THE ROBOT held the stick %.2f s (a busy PC): the screen steps on by itself after 0.40" % held, flush=True)
def tap(button): R.pup("tap", button, "0.12"); time.sleep(0.35)


def test_line(on):
    text = open(path("tablets.txt"), encoding="utf-8").read(); text = re.sub(r"(?m)^options \d.*\n?", "", text)
    open(path("tablets.txt"), "w", encoding="utf-8", newline="").write(text.rstrip("\n") + "\noptions %d\n" % on)


def opened():
    test_line(0); time.sleep(1.3); test_line(1)
    return until(lambda: st()["open"], 4)


def go(row):
    """the list and the rows walked to that setting, by the sticks; true = the screen says it is there"""
    for _ in range(20):
        s = st(); page = ROWS[row]["page"]
        if s["page"] == page and s["row"] == row: return True
        if s["page"] != page: push("lstick", 0, -1 if s["page"] < page else 1)
        else: push("rstick", 0, -1 if s["row"] < row else 1)
    return False


def number(text, word):
    if text is None: return None
    if word == "": m = re.match(rb"\s*([-+.\d]+)", text); return float(m.group(1)) if m else None
    got = [float(m) for m in re.findall(rb"(?m)^[ \t]*" + word.encode() + rb"[ \t]+([-+.\d]+)", re.sub(rb"#[^\n]*", b"", text))]
    return got[-1] if got else None


def body(): b = evp.fresh_state(0.1)["body_w"]; return b[0], b[2]
def walked(secs=0.8):
    a = body(); R.pup("set", "lstick=0,1"); time.sleep(secs); R.pup("set", "lstick=0,0"); time.sleep(0.4); b = body()
    return math.dist(a, b)


def play():
    mag = evp.fresh_state()["mag"]; n0 = P.log_len(); ok = opened(); s = st()
    P.check(ok, "the test line opens it (%d of %d pieces ready)" % (s["ready"], s["of"])); time.sleep(0.4)
    if not ok: [print("      " + l[:200]) for l in P.log_since(n0, "options:", "poolshow: panel")[-6:]]; return
    shot("1-open")
    h = evp.fresh_state()["hmd_room"]; at = s["at"]; P.check(abs(math.dist(at, h[:3]) - math.hypot(0.75, 0.15)) < 0.02 and at[2] < h[2], "it stands in front of the head: %.2f m away" % math.dist(at, h[:3]))
    push("rstick", 0, -1); P.check(st()["row"] == 1, "right stick down: the second row (%d)" % st()["row"])
    push("lstick", 0, -1); P.check(st()["page"] == 1, "left stick down: the second line of the list (%d)" % st()["page"]); shot("2-rumble")
    push("lstick", 0, -1); shot("3-brightness"); push("lstick", 0, 1); push("lstick", 0, 1); P.check(st()["page"] == 0 and st()["row"] == 1, "back up: the first line, its row as it was left")
    held = walked(); tap("b"); time.sleep(0.6); s = evp.fresh_state()
    P.check(not s["options"]["open"], "B shuts it"); P.check(s["mag"] == mag, "... and drops no magazine (%s, was %s)" % (s["mag"], mag)); free = walked()
    P.check(held < 0.05 < free, "the game got no stick while it was up: Ethan went %.2f m (the same push with it shut: %.2f m)" % (held, free))
    R.pup("set", "lstick=0,-1"); time.sleep(0.8); R.pup("set", "lstick=0,0"); time.sleep(0.4)


SAYS = {"right": "the right hand %.1f", "left": "the left hand %.1f", "melee": "melee ", "throw": "throwables ", "bare": "bare hands ", "single": "the single-hand guns ", "": "rumble.txt: strength %.2f"}


def said(row, value, n0):
    """the part's own words for that number, after n0"""
    w = row["word"]
    if row["file"] == "steadylight.txt":
        light = evp.fresh_state(0.1)["light"]
        if w == "ev": return abs(light["ev"] - value) < 0.02, "the light holds %.2f" % light["ev"]
        if w == "hold": return light["hold"] == bool(value), "the light says hold %s" % light["hold"]
        if w == "grading": return light["grading_off"] == (not value), "the light says grading off %s" % light["grading_off"]
        lines = P.log_since(n0, "steadylight:"); return any(("%.1f" % value) in l or ("%.2f" % value) in l for l in lines), (lines or ["(no line)"])[-1][:140]
    lines = P.log_since(n0, "smoothgate: smooth.txt", "haptics: rumble.txt"); want = SAYS[w]
    want = want % value if "%" in want else want + (("smoothed too" if value else "RAW") if w == "single" else ("ON" if value else "off"))
    return any(want in l for l in lines), want


def rows():
    if not P.check(opened(), "open"): return
    for i, r in enumerate(ROWS):
        if not P.check(go(i), "the sticks reach '%s / %s'" % (PAGES[r["page"]], r["label"])): continue
        before = bytes_of(r["file"]); was = st()["places"][i]; up = was < r["steps"]
        for turn in (1 if up else -1, -1 if up else 1):
            n0 = P.log_len(); start = st()["places"][i]; push("rstick", turn, 0); place = st()["places"][i]; value = r["first"] + (r["last"] - r["first"]) * place / r["steps"]
            wrote = until(lambda: number(bytes_of(r["file"]), r["word"]) is not None and abs(number(bytes_of(r["file"]), r["word"]) - value) < 1e-3, 2.0)
            taken = until(lambda: said(r, value, n0)[0], 4.0); ok, words = said(r, value, n0)
            P.check(place == start + turn and wrote and taken, "%s: %g, place %d -> %d; %s %s; %s" % (r["label"], value, start, place, r["file"], "says it" if wrote else "says %s" % number(bytes_of(r["file"]), r["word"]), words))
        now = bytes_of(r["file"])
        if before is not None and number(before, r["word"]) is not None: P.check(re.sub(rb"\s+", b" ", now) == re.sub(rb"\s+", b" ", before), "... and back: the file is what it was")
    there = go(3); was = st()["places"][3]; tap("a"); flipped = until(lambda: st()["places"][3] == 1 - was, 1.5); shot("4-melee-on"); P.check(there and flipped, "A flips an on / off row (%d -> %d)" % (was, st()["places"][3])); tap("a"); P.check(until(lambda: st()["places"][3] == was, 1.5), "... and back"); tap("b")


def pause():
    test_line(0); time.sleep(1.3)
    if st()["open"]: tap("b")
    tap("menu"); up = until(lambda: st()["pause"], 4); time.sleep(0.8); shot("5-pause")
    if not P.check(up, "the menu button: the mod sees the pause menu"): return
    was_mag = evp.fresh_state()["mag"]; n0 = P.log_len(); tap("y"); ok = until(lambda: st()["open"], 2); time.sleep(0.6); shot("6-over-the-pause-menu")
    P.check(ok, "Y: the screen opens%s" % ("" if ok else " NOT: " + " / ".join(P.log_since(n0, "options:"))[:300]))
    if ok:
        was = st()["row"]; push("rstick", 0, -1); P.check(st()["row"] == was + 1, "the sticks work in the pause (row %d -> %d)" % (was, st()["row"])); push("rstick", 0, 1); push("lstick", 0, -1); time.sleep(0.4); shot("7-pause-second-page"); push("lstick", 0, 1)
        tap("b"); time.sleep(0.5); s = st(); shot("8-shut"); P.check(not s["open"] and s["pause"], "B: shut, the pause menu still there")
    tap("b"); time.sleep(0.4); mag = evp.fresh_state()["mag"]; P.check(mag == was_mag, "B in the pause menu, twice by now: the magazine is where it was (%s, was %s)" % (mag, was_mag))
    tap("x"); P.check(until(lambda: evp.fresh_state(0.1)["bbutton"]["managing"], 5), "X: back in play")
    tap("y"); time.sleep(1.5); tap("b"); time.sleep(0.5); mag = evp.fresh_state()["mag"]; tap("x"); time.sleep(0.6); tap("x"); P.check(until(lambda: evp.fresh_state(0.1)["bbutton"]["managing"], 5) and mag == was_mag, "Y in play opens the game's own case, not our screen; B in it (it takes a thing up to move it) drops no magazine (%s)" % mag)
    P.check(not st()["open"], "... our screen stayed shut")


def shake(hand):
    """how far the drawn hand wanders while the robot's controller only trembles (puppet.py: 2 mm, 6 times a second), in mm"""
    at = [evp.fresh_state(0.045)[hand][:3] for _ in range(50)]; mid = [sum(p[i] for p in at) / len(at) for i in range(3)]
    return 1000 * math.sqrt(sum(math.dist(p, mid) ** 2 for p in at) / len(at))


def bare():
    old = bytes_of("smooth.txt")
    try:
        for word, item, what, plugin in (("melee", KNIFE, "the knife", "a melee weapon"), ("throw", BOMB, "a pipe bomb", "a throwable"), ("bare", 0, "bare hands", "bare hands")):
            open(path("smooth.txt"), "w").write("right 4\nleft 4\n"); P.gun(LEMI, 2.5); n0 = P.log_len()
            if item: P.gun(item, 4.0)
            else:   # the LEMI into its holster at the right shoulder: nothing in the hand
                P.right(P.spots()[0]); R.pup("tap", "rg", "0.15"); time.sleep(0.6); P.right(P.HOLD_R); time.sleep(2.0)
            raw = (shake("rhand_w"), shake("lhand_w")) if word == "bare" else None
            off = P.log_since(n0, "smoothgate:"); P.check(any("RAW (no gun in hand: %s" % plugin in l for l in off), "%s, its switch off: raw (%s)" % (what, (off or ["no line"])[-1][:110]))
            n0 = P.log_len(); open(path("smooth.txt"), "w").write("right 4\nleft 4\n%s 1\n" % word); time.sleep(3.5); on = P.log_since(n0, "smoothgate:")
            P.check(any("the right hand is smoothed, strength 4.0 (%s" % plugin in l for l in on), "%s, its switch on: smoothed (%s)" % (what, (on or ["no line"])[-1][:110]))
            if word == "bare":
                P.check(any("the left hand, free, is smoothed" in l for l in on), "... the free left hand too"); calm = (shake("rhand_w"), shake("lhand_w"))
                for name, r0, r1 in zip(("right", "left"), raw, calm): P.check(r1 < 0.65 * r0, "the drawn %s hand trembles less: %.2f mm raw, %.2f mm smoothed" % (name, r0, r1))
                with open(R.LOG, "rb") as f: lines = [l.decode("utf-8", "replace") for l in f.readlines()[n0:] if b"smooth:" in l]
                P.check(not any("FAILED" in l for l in lines), "no failure said")
    finally:
        if old is None: os.path.exists(path("smooth.txt")) and os.remove(path("smooth.txt"))
        else: open(path("smooth.txt"), "wb").write(old)
        P.gun(LEMI, 2.0)


if __name__ == "__main__":
    args = sys.argv[1:]; todo = [a for a in args if a in NAMES] or list(NAMES); rest = [a for a in args if a not in NAMES]
    if rest: os.makedirs(rest[0], exist_ok=True); WHERE["folder"] = rest[0]
    kept = {f: bytes_of(f) for f in list(FILES.values()) + ["tablets.txt"]}
    if not until(lambda: st()["ready"] == st()["of"], 60): print("      the pieces after a minute: %d of %d" % (st()["ready"], st()["of"]))
    try:
        for name in todo: print("--- " + name, flush=True); globals()[name]()
    finally:
        R.pup("set", "lstick=0,0"); R.pup("set", "rstick=0,0"); time.sleep(1.0)
        for f, was in kept.items():
            if was is None: os.path.exists(path(f)) and os.remove(path(f))
            else: open(path(f), "wb").write(was)
        print("      the settings files are as they were: %s" % all(bytes_of(f) == was for f, was in kept.items()))
    print("PASS" if not P.bad else "FAIL: %d of the checks" % len(P.bad)); sys.exit(1 if P.bad else 0)
