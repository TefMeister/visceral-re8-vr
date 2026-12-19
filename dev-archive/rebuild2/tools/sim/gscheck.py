"""gscheck.py -- RE8-198 (2026-12-19): how well a gun's collision shapes (gsfit.py's table) sit on its sampled surface
(gsprobe.py's points): for every surface point, the distance from it to the shapes' own surface. + = the shapes stop
short of the metal there (a finger would sink in that far), - = the shapes stand out of the metal that far.
    python gscheck.py <surface.json>
"""
import json, math, sys
import gsfit
SLIDE_AT = (0.0, 47.4, 58.6)
def frame(on):
    return SLIDE_AT if on == "Slide" else (0.0, 0.0, 0.0)
def tubes():
    out = []
    for name, on, x, y, z, ln, r, yaw, pitch in gsfit.LEMI:
        o = frame(on); c = (x + o[0], y + o[1], z + o[2])
        cy, sy, cp, sp = math.cos(math.radians(yaw)), math.sin(math.radians(yaw)), math.cos(math.radians(pitch)), math.sin(math.radians(pitch))
        d = (sy * cp, sp, cy * cp)
        a = tuple(c[i] - d[i] * ln / 2 for i in range(3)); b = tuple(c[i] + d[i] * ln / 2 for i in range(3))
        out.append((name, a, b, r))
    return out
def seg_dist(p, a, b):
    ab = [b[i] - a[i] for i in range(3)]; ap = [p[i] - a[i] for i in range(3)]
    L = sum(v * v for v in ab)
    t = 0.0 if L < 1e-9 else max(0.0, min(1.0, sum(ap[i] * ab[i] for i in range(3)) / L))
    q = [a[i] + ab[i] * t for i in range(3)]
    return math.sqrt(sum((p[i] - q[i]) ** 2 for i in range(3)))
def mag_to_gun(p): return gsfit.mag_to_gun(*p)
if __name__ == "__main__":
    pts = json.load(open(sys.argv[1]))
    T = tubes()
    rows = []
    for r in pts:
        if "point" not in r: continue
        p = r["point"]
        if r["on"] == "Slide": p = [p[i] + SLIDE_AT[i] for i in range(3)]
        elif r["on"] == "Magazine": p = list(mag_to_gun(p))
        best = min(((seg_dist(p, a, b) - rr, n) for n, a, b, rr in T), key=lambda x: x[0])
        rows.append((r["ray"], best[0], best[1]))
    for name, d, n in sorted(rows, key=lambda x: -abs(x[1])):
        flag = "  <-- short" if d > 1.5 else "  <-- stands out" if d < -1.5 else ""
        print("%-20s %+5.1f mm  (%s)%s" % (name, d, n, flag))
    ds = [abs(d) for _, d, _ in rows]
    print("points %d, mean |gap| %.2f mm, within 1.5 mm: %d" % (len(ds), sum(ds) / len(ds), sum(1 for d in ds if d <= 1.5)))
