"""grows.py <the game's shelf folder> [min-minutes] : RE8-320, what grows over the length of a run?

Reads every shelved run's samples (performance/<stamp>_samples.tsv: one row about every 6 s while the game ran: processor share,
memory in use and reserved, graphics card share and memory, threads) and, for every run of at least <min-minutes> (default 20),
compares the run's FIRST and LAST third and gives the climb per hour. Only rows with the game's window in front and answering count.
Prints one line a run, longest first, then how many runs climbed in each number. Reads only."""
import glob
import os
import statistics
import sys

COLS = ("cpu_pct", "rss_mb", "private_mb", "gpu_pct", "gpu_mem_mb", "threads")


def load(path):
    rows, names = [], None
    for line in open(path, encoding="utf-8", errors="replace"):
        p = line.rstrip("\n").split("\t")
        if line.startswith("#"):
            names = [x.strip("# ") for x in p]
            continue
        if names is None or len(p) < len(names):
            continue
        r = dict(zip(names, p))
        try:
            if r.get("in_front") != "1" or r.get("answering") != "1":
                continue
            rows.append({"t": float(r["t"]), **{c: float(r[c]) for c in COLS if r.get(c) not in (None, "")}})
        except ValueError:
            continue
    return rows


def slope_per_hour(rows, col):
    pts = [(r["t"], r[col]) for r in rows if col in r]
    if len(pts) < 20:
        return None
    mx = statistics.fmean(p[0] for p in pts)
    my = statistics.fmean(p[1] for p in pts)
    den = sum((p[0] - mx) ** 2 for p in pts)
    return 3600.0 * sum((p[0] - mx) * (p[1] - my) for p in pts) / den if den else None


def thirds(rows, col):
    v = [r[col] for r in rows if col in r]
    if len(v) < 30:
        return None, None
    n = len(v) // 3
    return statistics.median(v[:n]), statistics.median(v[-n:])


if __name__ == "__main__":
    shelf = sys.argv[1]
    least = float(sys.argv[2]) * 60 if len(sys.argv) > 2 else 1200.0
    out = []
    for f in sorted(glob.glob(os.path.join(shelf, "performance", "*_samples.tsv"))):
        rows = load(f)
        if not rows or rows[-1]["t"] - rows[0]["t"] < least:
            continue
        rows = [r for r in rows if r["t"] > 120]          # the first two minutes are loading
        out.append((rows[-1]["t"], os.path.basename(f)[:19], rows))
    out.sort(reverse=True)
    print("%d run(s) of %d minutes or more in front" % (len(out), least / 60))
    print("%-19s %5s | %s" % ("run", "min", " | ".join("%-22s" % c for c in COLS)))
    climbed = {c: 0 for c in COLS}
    for length, stamp, rows in out:
        cells = []
        for c in COLS:
            a, b = thirds(rows, c)
            s = slope_per_hour(rows, c)
            if a is None or s is None:
                cells.append("%-22s" % "-")
                continue
            cells.append("%-22s" % ("%.0f -> %.0f (%+.0f/h)" % (a, b, s)))
            if b > a * 1.10 and s > 0:
                climbed[c] += 1
        print("%-19s %5.0f | %s" % (stamp, length / 60, " | ".join(cells)))
    print("\nruns whose last third is more than a tenth above the first, of %d:" % len(out))
    for c in COLS:
        print("  %-12s %d" % (c, climbed[c]))
