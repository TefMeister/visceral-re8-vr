"""mainmenu.py -- FROM THE TITLE INTO A SAVED GAME WITHOUT A BLIND STEP (2026-12-25). Twice (2026-12-22 and 2026-12-25) the robot's stick went
one line too far in the main menu and began a NEW GAME. Here every step first asks the game which screen is up and which line is lit
(app.GUIManager's exclusiveTarget and its lastIndex, through probe.py), and Load Game is opened by the game's own call, so New Game
(line 0 of the main menu) is never one stick step away.

    python mainmenu.py <slot>       slot 1 = the first line under "Auto Save"; ends with "in the save" or says where it stopped, exit 1
    python mainmenu.py where        the screen and the lit line now
Needs probe.py in before the start and puppet.py run. It presses A only on the title, on the wanted line of the list, and on "Yes".
"""
import os, sys, time
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import probe, rackround as R

WHERE = '''local gm = sdk.get_managed_singleton("app.GUIManager"); if gm == nil then return "WHERE none -1" end
local t = gm:get_field("<exclusiveTarget>k__BackingField") or gm:get_field("exclusiveTarget"); if t == nil then return "WHERE none -1" end
local i = -1; for _, f in ipairs({"<lastIndex>k__BackingField", "lastIndex"}) do local ok, v = pcall(function() return t:get_field(f) end); if ok and type(v) == "number" then i = v end end
local ok, p = pcall(function() return t:call("get_process") end); if ok and p ~= nil then local ok2, v = pcall(function() return p:get_field("<selectedIndex>k__BackingField") or p:call("get_selectedIndex") end); if ok2 and type(v) == "number" then i = v end end
return "WHERE " .. t:get_type_definition():get_full_name() .. " " .. tostring(i)'''
LOAD = '''local gm = sdk.get_managed_singleton("app.GUIManager"); local t = gm:get_field("<exclusiveTarget>k__BackingField") or gm:get_field("exclusiveTarget")
if t == nil or t:get_type_definition():get_full_name() ~= "app.GUIMainMenu" then return "not the main menu" end t:call("onLoadGame"); return "asked"'''


def where():
    for l in probe.run(WHERE, 3.0).splitlines():
        if l.startswith("WHERE "): _, name, i = l.split(); return name.replace("app.", ""), int(float(i))
    return "no answer", -1


def until(want, secs, press=None):
    """waits for that screen; press = a key tapped every 3 s while another screen is up (only the title's A)"""
    end, pressed = time.time() + secs, 0.0
    while time.time() < end:
        w = where()
        if w[0] == want: return w
        if press and w[0] == "GUITitle" and time.time() - pressed > 3.0: R.pup("tap", press); pressed = time.time()
        time.sleep(0.5)
    return None


def player_here():
    """the mod's own log of THIS start says the player is there (the screen asked of the game stays "GUISaveLoad" all through play: stale)"""
    try:
        with open(os.path.join(os.environ.get("RE8_DIR", r"C:\Steam\steamapps\common\Resident Evil Village BIOHAZARD VILLAGE"), "re2_framework_log.txt"), "rb") as f: return b"ready: the player is here" in f.read()
    except OSError: return False


def stop(why): print("STOPPED: %s; now: %s %d" % ((why,) + where())); sys.exit(1)


if __name__ == "__main__":
    if len(sys.argv) < 2: sys.exit(__doc__)
    if sys.argv[1] == "where": print(*where()); sys.exit(0)
    slot = int(sys.argv[1]); w = where()
    # 2027-01-01: NEVER in play. The typewriter's SAVE list is the same screen class as Load Game (GUISaveLoad), and there A on a line
    # SAVES AT ONCE: run a second time after a start that had already loaded, this walked that list and pressed A on it. The mod's own
    # log says when the player is there ("ready: the player is here"); then this stops before any key.
    if player_here(): print("NOT RUN: the game is already in play (the player is there). A list up now is a typewriter's SAVE list: close it with the left X (puppet.py tap x)."); sys.exit(1)
    if w[0] != "GUISaveLoad":
        if not until("GUIMainMenu", 60, "a"): stop("the main menu did not come")
        time.sleep(1.0); print("the main menu:", probe.run(LOAD, 3.0).strip().replace("\n", " "))
        if not until("GUISaveLoad", 10): stop("the Load Game list did not come")
        time.sleep(1.0)
    for _ in range(3 * slot + 6):   # line 0 = Auto Save, line n = slot n
        name, i = where()
        if name != "GUISaveLoad": stop("the list is gone")
        if i == slot: break
        R.pup("set", "lstick=0,%d" % (-1 if i < slot else 1)); time.sleep(0.03); R.pup("set", "lstick=0,0"); time.sleep(1.2)
    else: stop("line %d of the list was never lit" % slot)
    time.sleep(0.4)
    if where() != ("GUISaveLoad", slot): stop("the lit line moved")
    R.pup("tap", "a"); w = until("GUIDialog", 6)
    if not w:
        # 2027-01-01: the save loaded two seconds after the A with no question ever seen as the screen on top; the start then said
        # "NOT in play" about a game that was. The mod's log knows.
        time.sleep(4.0)
        if player_here(): print("line %d chosen; no question was seen, but the player is there: in the save" % slot); sys.exit(0)
        stop("no question after A on line %d" % slot)
    print("line %d chosen; the question's lit answer: %d (0 = Yes)" % (slot, w[1]))
    if w[1] not in (0, -1): stop("the question does not have Yes lit")
    time.sleep(0.8); R.pup("tap", "a"); print("loading"); time.sleep(3.0); print("now:", *where())
