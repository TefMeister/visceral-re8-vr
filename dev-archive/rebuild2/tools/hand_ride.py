"""Does Ethan's drawn hand ride the real controller? Reads a Village rebuild-2 walk file.
For each hand: the best frame lag between the drawn hand's motion and the controller's motion,
the spread of the hand-to-controller offset, and frames where the drawn hand jumps while the
controller is calm. Only frames with: no cutscene, hands usable, both tracked, game arms off."""
import csv, math, sys

path = sys.argv[1]
rows = []
with open(path, newline="") as fh:
    fh.readline()
    rd = csv.DictReader(fh)
    for r in rd:
        try:
            f = int(r["flags"])
        except (ValueError, KeyError, TypeError):
            continue
        if f & 1 or not f & 2 or f & 32 or f & 64 or f & 128:
            rows.append(None)
            continue
        try:
            g = {s: tuple(float(r[f"g{s}_{a}"]) for a in "xyz") for s in "LR"}
            c = {s: tuple(float(r[f"c{s}_{a}"]) for a in "xyz") for s in "LR"}
            e = {s: tuple(float(r[f"e{s}_{a}"]) for a in "xyz") for s in "LR"}
            dt = float(r["dt_ms"])
        except (ValueError, KeyError, TypeError):
            rows.append(None)
            continue
        bad = any(not (0.02 < math.sqrt(sum(x * x for x in v[s])) < 1.2) for v in (g, c) for s in "LR")
        rows.append(None if bad else (g, c, e, dt, f))

def sub(a, b): return tuple(x - y for x, y in zip(a, b))
def ln(a): return math.sqrt(sum(x * x for x in a))
def dot(a, b): return sum(x * y for x, y in zip(a, b))

good = sum(1 for r in rows if r)
print(f"{path.split('/')[-1]}: {len(rows)} frames, {good} usable (hands free, tracked, no cutscene)")
weap = sum(1 for r in rows if r and r[4] & 4)
print(f"  frames with a weapon out: {weap}")

for s in "LR":
    # motion per frame
    gv, cv = [], []
    for i in range(1, len(rows)):
        a, b = rows[i - 1], rows[i]
        if a and b:
            gv.append(sub(b[0][s], a[0][s])); cv.append(sub(b[1][s], a[1][s]))
        else:
            gv.append(None); cv.append(None)
    best = None
    for lag in range(-3, 4):
        num = den1 = den2 = 0.0
        for i in range(len(gv)):
            j = i - lag
            if 0 <= j < len(cv) and gv[i] and cv[j]:
                num += dot(gv[i], cv[j]); den1 += dot(gv[i], gv[i]); den2 += dot(cv[j], cv[j])
        corr = num / math.sqrt(den1 * den2) if den1 and den2 else 0
        print(f"  {s} hand: lag {lag:+d} frames -> match {corr:.3f}")
        if best is None or corr > best[1]: best = (lag, corr)
    print(f"  {s} hand BEST: drawn hand {'behind' if best[0] > 0 else 'ahead of' if best[0] < 0 else 'in step with'} the controller by {abs(best[0])} frame(s), match {best[1]:.3f}")
    # offset spread
    offs = [sub(r[0][s], r[1][s]) for r in rows if r]
    n = len(offs)
    mean = tuple(sum(o[k] for o in offs) / n for k in range(3))
    spread = math.sqrt(sum(ln(sub(o, mean)) ** 2 for o in offs) / n)
    print(f"  {s} hand offset from controller: mean {ln(mean)*100:.1f} cm, spread {spread*100:.1f} cm (wrist turns move it; not lag)")
    # jumps: drawn hand moves > 3 cm in one frame while controller moves < 0.5 cm
    jumps = sum(1 for i in range(len(gv)) if gv[i] and ln(gv[i]) > 0.03 and ln(cv[i]) < 0.005)
    print(f"  {s} hand jumps with the controller calm: {jumps}")
    # forearm length (elbow to hand) steadiness
    fl = [ln(sub(r[0][s], r[2][s])) for r in rows if r and ln(r[2][s]) > 0]
    if fl:
        m = sum(fl) / len(fl); sd = math.sqrt(sum((x - m) ** 2 for x in fl) / len(fl))
        print(f"  {s} forearm (elbow to hand): {m*100:.1f} cm, varies {sd*100:.2f} cm, range {min(fl)*100:.1f}-{max(fl)*100:.1f}")

# walkrec 3 (b196 on): the gun in the right hand's own frame. Riding exactly = it never moves while held.
gun, has_gun_cols = [], False
with open(path, newline="") as fh:
    fh.readline()
    rd = csv.DictReader(fh)
    has_gun_cols = "gun_ok" in (rd.fieldnames or [])
    if has_gun_cols:
        for r in rd:
            try:
                if r["gun_ok"] != "1":
                    gun.append(None); continue
                gun.append((tuple(float(r[f"wh_{a}"]) for a in "xyz"),
                            tuple(float(r[f"gR_{a}"]) for a in "xyz")))
            except (ValueError, KeyError, TypeError):
                gun.append(None)
if not has_gun_cols:
    print("  no gun columns: a file from before b196")
else:
    held = [g for g in gun if g]
    print(f"  gun read in {len(held)} frames")
    runs, cur = [], []
    for g in gun:   # stretches of continuous holding (a swap or holster ends one)
        if g: cur.append(g)
        elif cur: runs.append(cur); cur = []
    if cur: runs.append(cur)
    worst_step, steps, fast = 0.0, 0, []
    for run in runs:
        for a, b in zip(run, run[1:]):
            step = ln(sub(b[0], a[0])); hand = ln(sub(b[1], a[1]))
            worst_step = max(worst_step, step); steps += 1
            if hand > 0.01: fast.append(step)
    if steps:
        print(f"  gun in the hand's frame, picture to picture: biggest move {worst_step*1000:.1f} mm over {steps} steps")
    if fast:
        print(f"  ... while the hand moved over 1 cm a picture: average {sum(fast)/len(fast)*1000:.2f} mm, worst {max(fast)*1000:.1f} mm ({len(fast)} pictures)")
    print("  (0 mm = the gun rides the hand exactly; a move that grows with hand speed = the gun is a picture behind)")

# how close the right hand comes to the left forearm (the wrist rest)
best_d = []
for r in rows:
    if not r: continue
    a, b, p = r[2]["L"], r[0]["L"], r[0]["R"]
    if ln(a) == 0: continue
    ab = sub(b, a); t = max(0.0, min(1.0, dot(sub(p, a), ab) / dot(ab, ab)))
    q = tuple(a[k] + ab[k] * t for k in range(3))
    best_d.append(ln(sub(p, q)))
if best_d:
    best_d.sort()
    print(f"  right hand to left forearm: closest {best_d[0]*100:.1f} cm; under 10 cm in {sum(1 for d in best_d if d < 0.10)} frames")
