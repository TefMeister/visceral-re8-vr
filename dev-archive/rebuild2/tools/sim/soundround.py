"""soundround.py -- RE8-226 (2026-12-25): WHICH HANDLING SOUNDS PLAY, HOW LOUD THE GAME IS AT THAT MOMENT, AND DO THE GAME'S OWN GO QUIET?
Runs another robot test (a shot, a dry pull, the pump or bolt by hand, a magazine) and prints what the mod said about every sound
meanwhile, each with the game's own level (gameloud.ps1: the number Windows keeps for the game alone, nothing is recorded).

    python soundround.py pumpround M1897     python soundround.py boltrightround - rounds     python soundround.py rackround LEMI empty
"level 0.31 (before 0.04)" = the loudest look in the 0.35 s from the line on, and the middle of the 0.5 s before it.
What it cannot tell: how it sounds. "played" = the gun's own sound box knows that sound and was asked for it.
"""
import os, re, statistics, subprocess, sys, tempfile
HERE = os.path.dirname(os.path.abspath(__file__)); sys.path.insert(0, HERE)
import rackround as R
WORDS = ("gunsounds: the", "gunfoley: the", "dryclick: the", ": a shot: its ")

def secs(t): h, m, s = t.split(":"); return int(h) * 3600 + int(m) * 60 + float(s)

if __name__ == "__main__":
    if len(sys.argv) < 2: sys.exit(__doc__)
    n0 = sum(1 for _ in open(R.LOG, "rb")); levels = os.path.join(tempfile.mkdtemp(prefix="gameloud-"), "levels.txt")
    pid = re.search(r'"re8\.exe","(\d+)"', subprocess.run(["tasklist", "/fo", "csv", "/fi", "imagename eq re8.exe"], capture_output=True, text=True).stdout)
    if not pid: sys.exit("Village is not running")
    ear = subprocess.Popen(["powershell", "-NoProfile", "-ExecutionPolicy", "Bypass", "-File", os.path.join(HERE, "gameloud.ps1"), "-Id", pid[1], "-Secs", "300", "-Out", levels], stdout=subprocess.PIPE, text=True)
    r = subprocess.run([sys.executable, "-B", os.path.join(HERE, sys.argv[1] + ".py")] + ["" if a == "-" else a for a in sys.argv[2:]], capture_output=True, text=True, errors="replace")
    open(levels + ".stop", "w").close(); print("the ear: " + ear.communicate(timeout=20)[0].strip())
    print("\n".join(l[:200] for l in r.stdout.splitlines()[-4:]))
    looks = [(secs(a), float(b)) for a, b in (l.split() for l in open(levels))] if os.path.exists(levels) else []
    said = []
    for i, raw in enumerate(open(R.LOG, "rb")):
        l = raw.decode("utf-8", "replace"); t = re.search(r"\d\d:\d\d:\d\d\.\d+", l)
        if i >= n0 and t and any(w in l for w in WORDS): said.append((secs(t[0]), l.split("[visceral-re8] ")[-1].strip()))
    for t, l in said:
        now, was = [v for a, v in looks if t - 0.03 <= a <= t + 0.35], [v for a, v in looks if t - 0.55 <= a < t - 0.05]
        print("   level %s (before %s)  %s" % ("%.3f" % max(now) if now else "?", "%.3f" % statistics.median(was) if was else "?", l[:150]))
    if looks: print("the game over the whole test: middle %.3f, loudest %.3f, %d looks" % (statistics.median(v for _, v in looks), max(v for _, v in looks), len(looks)))
    print("sounds asked for %d, not known by the gun %d, the game's own kept quiet %d time(s), empty clicks %d" % (
        sum("gunsounds: the" in l for _, l in said), sum("NOT KNOW" in l or "NO SOUND BOX" in l for _, l in said), sum("kept quiet" in l for _, l in said), sum("click (" in l for _, l in said)))
