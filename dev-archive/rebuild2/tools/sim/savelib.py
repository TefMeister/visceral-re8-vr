"""savelib.py -- Village's own named saves (2026-12-21), so a robot run starts from a NAME, never a bare slot number.

Why (memory named-saves-every-game, Tefa 2026-12-10: "please use the save game thing for all games"): slot numbers stop
meaning anything once Tefa plays on. Silent Hill 2 has saveswap.py; this is Village's, smaller: the game itself keeps
the slots (data000.bin = Auto Save, data00NSlot.bin = Load Game slot N, data00-1.bin = the system file).

    python savelib.py keep <slot> <name> "<where Ethan stands, what is in hand>"   copy slot N's file into the library
    python savelib.py list                       every named save with its note, date and hash
    python savelib.py put <name> [slot=1]        game CLOSED: the named save goes into Load Game slot N (the old file
                                                 is copied away first, beside the library)
    python savelib.py hashes                     one line per file of the save folder (name, size, sha256 head)
    python savelib.py same <before.json>         compare the save folder with an earlier `hashes --json` (exit 1 if not)

The library lives beside the game's save folder, outside Steam's synced folder: <userdata>/1196590/vr-named-saves/<name>/
(save.bin + about.json), never in a repo. A name is small letters, digits and dashes; `keep` never overwrites a name.
Nothing here prints the Steam id.
"""
import glob, hashlib, json, os, re, shutil, subprocess, sys, time

SAVES = sorted(glob.glob(r"C:\Steam\userdata\*\1196590\remote\win64_save"))
NAMED = os.path.join(os.path.dirname(os.path.dirname(SAVES[0])), "vr-named-saves") if SAVES else None


def slot_file(slot):
    return os.path.join(SAVES[0], "data000.bin" if int(slot) == 0 else "data%03dSlot.bin" % int(slot))


def sha(path):
    with open(path, "rb") as f:
        return hashlib.sha256(f.read()).hexdigest()


def hashes():
    d = SAVES[0]
    return {n: [os.path.getsize(os.path.join(d, n)), sha(os.path.join(d, n))] for n in sorted(os.listdir(d))
            if os.path.isfile(os.path.join(d, n))}


def game_running():
    out = subprocess.run(["tasklist", "/FO", "CSV", "/NH", "/FI", "IMAGENAME eq re8.exe"], capture_output=True, text=True).stdout
    return '"re8.exe"' in out.lower()


def main(a):
    if not SAVES:
        sys.exit("savelib: Village's save folder was not found")
    if not a or a[0] in ("-h", "--help"):
        print(__doc__); return 0
    cmd = a[0]
    if cmd == "keep":
        slot, name, note = a[1], a[2], (a[3] if len(a) > 3 else "")
        if not re.fullmatch(r"[a-z0-9-]+", name):
            sys.exit("savelib: a name is small letters, digits and dashes")
        dst = os.path.join(NAMED, name)
        if os.path.exists(dst):
            sys.exit("savelib: '%s' is already kept: pick a new name" % name)
        src = slot_file(slot)
        os.makedirs(dst)
        shutil.copy2(src, os.path.join(dst, "save.bin"))
        json.dump({"name": name, "from_slot": int(slot), "note": note, "kept": time.strftime("%Y-%m-%d %H:%M"),
                   "file_date": time.strftime("%Y-%m-%d %H:%M", time.localtime(os.path.getmtime(src))),
                   "sha256": sha(src)}, open(os.path.join(dst, "about.json"), "w"), indent=1)
        print("kept '%s' from slot %s" % (name, slot)); return 0
    if cmd == "list":
        for d in sorted(glob.glob(os.path.join(NAMED or "", "*", "about.json"))):
            j = json.load(open(d))
            print("%-20s %s  (slot %s file of %s)  %s" % (j["name"], j["sha256"][:10], j["from_slot"], j["file_date"], j["note"]))
        return 0
    if cmd == "put":
        name, slot = a[1], (a[2] if len(a) > 2 else "1")
        src = os.path.join(NAMED, name, "save.bin")
        if not os.path.isfile(src):
            sys.exit("savelib: no named save '%s' (savelib.py list)" % name)
        if game_running():
            sys.exit("savelib: Village is running: close it first")
        dst = slot_file(slot)
        if os.path.isfile(dst) and sha(dst) == sha(src):
            print("slot %s already holds '%s'" % (slot, name)); return 0
        if os.path.isfile(dst):
            away = os.path.join(NAMED, "_replaced", time.strftime("%Y-%m-%d_%H-%M-%S"))
            os.makedirs(away, exist_ok=True)
            shutil.copy2(dst, away)
        shutil.copy2(src, dst)
        print("slot %s now holds '%s'" % (slot, name)); return 0
    if cmd == "hashes":
        h = hashes()
        if "--json" in a:
            print(json.dumps(h))
        else:
            for n, (size, s) in h.items():
                print("%-16s %8d  %s" % (n, size, s[:12]))
        return 0
    if cmd == "same":
        before, now = json.load(open(a[1])), hashes()
        diff = sorted(n for n in set(before) | set(now) if before.get(n) != now.get(n))
        print("save folder unchanged" if not diff else "CHANGED: " + ", ".join(diff))
        return 1 if diff else 0
    print(__doc__); return 2


if __name__ == "__main__":
    sys.exit(main(sys.argv[1:]))
