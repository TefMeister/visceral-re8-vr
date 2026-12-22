"""zoneset.py -- RE8-223 (2026-12-22): set a gun's zone numbers in the game folder's zones.json from the command line, so the
zones can be moved onto their parts by pictures (gunview.py) with the spheres shown (spheres.txt in the data folder).
The mod reads zones.json again within a twentieth of a second: no relaunch.

    python zoneset.py <gun number> <zone> key=value ...     e.g.  python zoneset.py 3042 slide x=-0.04 y=0.01 z=0 r=0.06
    python zoneset.py <gun number>                          print that gun's entry
    python zoneset.py <gun number> where                    each zone's middle in the GUN's own frame (mm), from the state file
Zones the mod reads: slide (the bolt / pump / charging handle), slide-left, mag, mag-hc, grip, well. Offsets are metres in
the gun's own axes (+x its left, +y up, +z to the muzzle) from the zone's anchor (the part's joint, the magazine's joint,
the front grip's spot, the magazine's seat). The app (Enhanced VR Presence) must be closed: it writes the same file.
"""
import json, os, sys
HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
import evp

FILE = os.path.join(evp.DATA, "zones.json")

def qrot(q, v):
    x, y, z, w = q
    tx, ty, tz = 2 * (y * v[2] - z * v[1]), 2 * (z * v[0] - x * v[2]), 2 * (x * v[1] - y * v[0])
    return [v[0] + w * tx + (y * tz - z * ty), v[1] + w * ty + (z * tx - x * tz), v[2] + w * tz + (x * ty - y * tx)]

def where():
    s = evp.fresh_state(); g = s["gun_w"]; q = g[3:7]; qi = [-q[0], -q[1], -q[2], q[3]]
    for z in s.get("zones", []):
        l = qrot(qi, [z["w"][i] - g[i] for i in range(3)])
        print("%-8s %5d %5d %5d mm (left, up, to the muzzle), r %.3f" % (z["id"], round(l[0] * 1000), round(l[1] * 1000), round(l[2] * 1000), z["r"]))

if __name__ == "__main__":
    if len(sys.argv) < 2: sys.exit(__doc__)
    gun = sys.argv[1]
    d = json.load(open(FILE, encoding="utf-8"))
    if len(sys.argv) == 2: print(json.dumps(d.get(gun, {}), indent=1)); sys.exit(0)
    if sys.argv[2] == "where": where(); sys.exit(0)
    zone = d.setdefault(gun, {}).setdefault(sys.argv[2], {})
    for kv in sys.argv[3:]:
        k, v = kv.split("=", 1)
        zone[k] = (v == "true") if v in ("true", "false") else v if k == "axis" else float(v)
    tmp = FILE + ".tmp"
    json.dump(d, open(tmp, "w", encoding="utf-8"), separators=(",", ":"))
    os.replace(tmp, FILE)
    print(gun, sys.argv[2], zone)
