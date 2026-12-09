"""probe.py -- the outside half of visceral_re8_probe.lua (2026-12-09): a console into the running game for a test
session with no connector installed. DEV ONLY: `in` puts the probe script into the game, `out` takes it away again.

    python probe.py in                  copy visceral_re8_probe.lua into reframework/autorun (before the game starts)
    python probe.py out                 take it out again, with its two files
    python probe.py run "<lua text>"    run the text in the game; prints what it returned (waits up to 6 s)
    python probe.py file some.lua       the same, the text from a file
    python probe.py open <row> [secs]   keep a Grip Zones row open (zones_open.json) for secs (default 30): mag, well, part
It never brings the game's window forward and never touches the real mouse or keyboard.
"""
import json, os, shutil, sys, time

HERE = os.path.dirname(os.path.abspath(__file__))
GAME = r"C:\Steam\steamapps\common\Resident Evil Village BIOHAZARD VILLAGE"
AUTORUN = os.path.join(GAME, "reframework", "autorun", "visceral_re8_probe.lua")
DATA = os.path.join(GAME, "reframework", "data", "visceral_re8")
IN, OUT, OPEN = os.path.join(DATA, "probe_in.lua"), os.path.join(DATA, "probe_out.txt"), os.path.join(DATA, "zones_open.json")
SEQ = os.path.join(HERE, "__pycache__", "probe_seq.txt")

def run(text, wait=6.0):
    try: n = int(open(SEQ).read())
    except Exception: n = 0
    n += 1
    os.makedirs(os.path.dirname(SEQ), exist_ok=True)
    open(SEQ, "w").write(str(n))
    before = os.path.getmtime(OUT) if os.path.exists(OUT) else 0
    open(IN, "w", encoding="utf-8").write("-- " + str(n) + "\n" + text)      # the number makes every text a new one
    end = time.time() + wait
    while time.time() < end:
        time.sleep(0.2)
        if os.path.exists(OUT) and os.path.getmtime(OUT) != before:
            time.sleep(0.05)
            return open(OUT, encoding="utf-8", errors="replace").read()
    return "NO ANSWER in %.0f s (is the game in play with the probe installed?)" % wait

def keep_open(row, secs=30.0):
    end = time.time() + secs
    while time.time() < end:
        tmp = OPEN + ".new"
        json.dump({"key": row, "t": int(time.time())}, open(tmp, "w"))
        try: os.replace(tmp, OPEN)
        except PermissionError: pass
        time.sleep(0.5)

if __name__ == "__main__":
    a = sys.argv[1:]
    if not a: print(__doc__)
    elif a[0] == "in": shutil.copyfile(os.path.join(HERE, "visceral_re8_probe.lua"), AUTORUN); print("the probe is in the game folder")
    elif a[0] == "out":
        for p in (AUTORUN, IN, OUT):
            if os.path.exists(p): os.remove(p)
        print("the probe is out of the game folder")
    elif a[0] == "run": print(run(a[1]))
    elif a[0] == "file": print(run(open(a[1], encoding="utf-8").read()))
    elif a[0] == "open": keep_open(a[1], float(a[2]) if len(a) > 2 else 30.0)
