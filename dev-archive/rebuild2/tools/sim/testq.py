"""testq.py -- rebuild 2 (2026-12-27): THE ROBOT'S TEST QUEUE: only what needs testing is run, every test a row with an ID.

Tefa, 2026-12-27 (after the same 14-minute reload set was started for a change that could not touch half of it): "the tests
game runs have to be for what needs testing, and i guess your tests are gonna need ID rows as well that get added and deleted
as these tests are being done".

HOW IT WORKS
  A change is built  ->  `need` reads which source files changed and, from testmap.txt (file pattern -> the checks that
                         change could break), puts one row per check into the queue. A file no pattern names is SAID, so the
                         map grows instead of the whole suite being run "to be safe".
  The robot run      ->  `run` plays the open rows one after the other. A pass takes the row OUT of the queue (one dated line
                         in testq-done.tsv is what stays). A fail keeps the row, marked FAIL with its last line, and the run
                         STOPS there (Tefa 2026-12-26: stop at the first clear fail).
  The build to wear  ->  the full suite, once (reloadsuite.sh), as before. Not this tool's job.
IDs: RT-001, RT-002 ... ; a number is never used twice (testq-next.txt). Rows: testq.tsv (ID, added, check, why, state).

    python testq.py need [git-ref]        rows for what changed since git-ref (default origin/main) + what is not committed
    python testq.py add "<check>" "<why>" one row by hand, e.g.  add "steerround F2:mag" "RE8-346 the magazine rule"
    python testq.py list                  the open rows
    python testq.py run                   play the open rows (Village in play on the pretend headset, as every check needs)
    python testq.py done RT-007 "<what was seen>"     a row checked another way: out, with that line
    python testq.py drop RT-007 "<why>"               a row that is not needed after all: out, with the reason
A check is "<script without .py> <arguments>", exactly what reloadsuite.sh's run lines hold.
"""
import datetime, fnmatch, os, re, subprocess, sys

HERE = os.path.dirname(os.path.abspath(__file__))
QUEUE, DONE, NEXT, MAP = (os.path.join(HERE, n) for n in ("testq.tsv", "testq-done.tsv", "testq-next.txt", "testmap.txt"))
REPO_SRC = "dev-archive/rebuild2/"


def now(): return datetime.datetime.now().strftime("%Y-%m-%d %H:%M")
def rows():
    if not os.path.exists(QUEUE): return []
    return [l.rstrip("\r\n").split("\t") for l in open(QUEUE, encoding="utf-8") if l.strip()]
def save(rs):
    with open(QUEUE, "w", encoding="utf-8", newline="\n") as f:
        for r in rs: f.write("\t".join(r) + "\n")
def new_id():
    n = int(open(NEXT).read().strip()) if os.path.exists(NEXT) else 1
    open(NEXT, "w").write(str(n + 1))
    return "RT-%03d" % n
def leave(row, how, line):
    with open(DONE, "a", encoding="utf-8", newline="\n") as f: f.write("\t".join([row[0], row[1], now(), row[2], row[3], how, line]) + "\n")
    save([r for r in rows() if r[0] != row[0]])

def add(check, why):
    rs = rows()
    for r in rs:
        if r[2] == check:
            if why not in r[3]: r[3] += "; " + why; save(rs)
            return r[0], False
    rid = new_id(); rs.append([rid, now(), check, why, "open"]); save(rs)
    return rid, True

def read_map():
    out = []
    for l in open(MAP, encoding="utf-8"):
        l = l.split("#")[0].strip()
        if "->" not in l: continue
        pats, checks = l.split("->", 1)
        out.append(([p.strip() for p in pats.split(",") if p.strip()], [c.strip() for c in checks.split(";") if c.strip()]))
    return out

def need(ref):
    top = subprocess.run(["git", "-C", HERE, "rev-parse", "--show-toplevel"], capture_output=True, text=True).stdout.strip()
    names = set()
    for cmd in (["diff", "--name-only", ref], ["diff", "--name-only"], ["ls-files", "--others", "--exclude-standard"]):
        names.update(subprocess.run(["git", "-C", top] + cmd, capture_output=True, text=True).stdout.split("\n"))
    files = sorted(n[len(REPO_SRC):] for n in names if n.startswith(REPO_SRC) and not n.startswith(REPO_SRC + "tools/sim/"))
    rules, unknown = read_map(), []
    for f in files:
        base, hit = os.path.basename(f), False
        for pats, checks in rules:
            if any(fnmatch.fnmatch(base, p) or fnmatch.fnmatch(f, p) for p in pats):
                hit = True
                for c in checks:
                    if c == "none": continue
                    rid, fresh = add(c, base)
                    if fresh: print("%s  %-28s for %s" % (rid, c, base))
        if not hit: unknown.append(f)
    if unknown: print("NO RULE in testmap.txt for: " + ", ".join(unknown) + "  (decide which checks they need, add the rows by hand AND a line to the map)")
    listing()

def listing():
    rs = rows()
    if not rs: print("the queue is empty: nothing needs a robot run"); return
    for r in rs: print("%s  %-5s %-28s %s" % (r[0], r[4].split(" ")[0], r[2], r[3][:110]))
    print("%d open" % len(rs))

def keeper():
    """is `evp.py run` going? Without it the mod takes no command at all (gun:<item>), and a check runs on whatever gun is in hand (2026-12-30)"""
    import evp, time
    def stamp(): return os.path.getmtime(evp.SAID) if os.path.exists(evp.SAID) else 0
    a = stamp(); time.sleep(1.5); return stamp() != a

def run():
    if rows() and not keeper(): print("STOPPED before the first check: `python -u evp.py run` is not going (nor the app): the mod would take no gun change"); return 2
    for r in list(rows()):
        if "re8.exe" not in subprocess.run("tasklist", capture_output=True, text=True, shell=True).stdout.lower(): print("STOPPED: Village is not running"); return 2
        a = r[2].split()
        out = subprocess.run([sys.executable, "-u", os.path.join(HERE, a[0] + ".py")] + a[1:], stdout=subprocess.PIPE, stderr=subprocess.STDOUT, text=True, errors="replace").stdout   # 2026-12-30: its error text is kept too (RT-074 died without a word)
        keep = os.path.join(HERE, "__pycache__", "testq"); os.makedirs(keep, exist_ok=True)
        open(os.path.join(keep, r[0] + ".txt"), "w", encoding="utf-8").write(out)
        lines = [re.sub(r"^[A-Z]{5,} (?=PASS |FAIL )", "", l) for l in out.split("\n")]   # "MAGSEEN PASS (0 fail)" is a verdict too (2026-12-29)
        verdict = [l for l in lines if l.startswith(("PASS", "FAIL")) or " pass" in l]
        last = (verdict[-1] if verdict else (out.strip().split("\n") or ["no output"])[-1])[:200]
        bad = any(l.startswith("FAIL") for l in verdict) or not verdict
        print("%s  %s  %s: %s" % (r[0], "FAIL" if bad else "PASS", r[2], last))
        if bad:
            rs = rows()
            for x in rs:
                if x[0] == r[0]: x[4] = "FAIL " + now() + " " + last
            save(rs); print("stopped at the first fail; its whole text: __pycache__/testq/%s.txt" % r[0]); return 1
        leave(r, "pass", last)
    print("the queue is empty"); return 0

if __name__ == "__main__":
    a = sys.argv[1:]
    act = a[0] if a else "list"
    if act == "need": need(a[1] if len(a) > 1 else "origin/main")
    elif act == "add": rid, fresh = add(a[1], a[2] if len(a) > 2 else "by hand"); print(rid, "added" if fresh else "was there already")
    elif act == "list": listing()
    elif act == "run": sys.exit(run())
    elif act in ("done", "drop"):
        r = next((x for x in rows() if x[0] == a[1]), None)
        if r is None: sys.exit("no open row " + a[1])
        leave(r, "checked by hand" if act == "done" else "dropped", a[2] if len(a) > 2 else ""); print(a[1], "out of the queue")
    else: print(__doc__)
