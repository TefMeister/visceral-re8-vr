"""neighbour.py -- RE8-223 (2026-12-25): DOES A NEIGHBOUR'S SPOT TAKE THE HAND? and DOES THE HAND JUMP AT THE F2's BOLT?

    python neighbour.py spots [name ...]     each long gun in the robot's hand; the left hand is glided to the middle of every spot the gun has and to four
                                             places 2 cm round it; the mod's own word for the spot it would take (lspot_at) is written down. The magazine's
                                             spots are asked with the magazine in, as a player finds them.
    python neighbour.py bolt                 the F2 held by the front (LG, then LT); RG at the bolt, back, forward, let go, with both drawn hands and both
                                             controllers written down EVERY FRAME by a script in the game (probe): the biggest step of a hand in one frame, next
                                             to the controllers' own step.
Needs Village in play on the OpenXR Simulator (robot_boot_slot.sh), puppet.py run, evp.py run; the app closed. Tefa's learned holds are kept and put back.
"""
import atexit, json, os, sys, time
HERE = os.path.dirname(os.path.abspath(__file__)); sys.path.insert(0, HERE)
import evp, probe, maground as M, rackround as R, boltrightround as BR
from gunsurvey import GUNS

LONG = ["F2", "WCX", "Dragoon", "SYG-12", "W870", "M1897"]
ROUND = [(0, 0, 0), (0.02, 0, 0), (-0.02, 0, 0), (0, 0.02, 0), (0, -0.02, 0)]


def take(item):
    d = evp.load(); M.say(cmd="gun:%d" % item, cmd_seq=int(d.get("cmd_seq", 0)) + 1, puppet=0, lg=0, zone="", pose=None)
    R.pup("set", "lg=0", "lt=0", "rg=0", "rt=0"); R.pup("hold", "village"); time.sleep(6)


def mod_cm():
    """the mod's OWN distance (cm) from the hand it measures with to each spot (zones_state.json): no guess of ours about where the palm is"""
    for _ in range(20):
        try: return {("part" if z["key"] == "slide" else z["key"]): z["hand_cm"] for z in json.load(open(os.path.join(evp.DATA, "zones_state.json")))["zones"]}
        except Exception: time.sleep(0.03)
    return {}


SHIFT = [0.0, 0.0, 0.0]      # from the controller to the point the mod measures from, room axes


def learn(m):
    """SHIFT from five places of the controller: the one that best explains every distance the mod wrote (Gauss-Newton)"""
    import numpy as np
    s = evp.fresh_state(); base = evp.to_room(m, next(z for z in s["zones"] if z["id"] == "grip")["w"]); seen = []
    for off in ((0, 0.05, 0.25), (0.22, 0.05, 0.12), (-0.22, 0.05, 0.12), (0, 0.27, 0.10), (0, -0.20, 0.15)):
        c = [base[k] + off[k] for k in range(3)]; R.glide(c, 0.35); s = evp.fresh_state(0.5); cm = mod_cm()
        seen += [(c, evp.to_room(m, z["w"]), cm[z["id"]] / 100) for z in s["zones"] if z["id"] in ("part", "mag", "grip") and cm.get(z["id"], -1) > 0]
    x = np.zeros(3)
    for _ in range(30):
        v = np.array([np.add(c, x) - z for c, z, d in seen]); l = np.linalg.norm(v, axis=1); r = l - np.array([d for c, z, d in seen])
        x -= np.linalg.lstsq(v / l[:, None], r, rcond=None)[0]
    SHIFT[:] = [float(a) for a in x]; print("   the mod's hand point is %.1f %.1f %.1f cm from the controller (explains %d distances to %.1f cm)" % (*[100 * a for a in SHIFT], len(seen), 100 * float(np.abs(r).max())))


def palm_to(m, row, off):
    """the mod's hand point to the spot's middle + off (room axes): the spot the mod would take, and the mod's own distance to the one meant"""
    at, s = R.zone_room(m, row)
    if at is None: return None
    R.glide([at[k] + off[k] - SHIFT[k] for k in range(3)], 0.35); s = evp.fresh_state(0.5)
    return (s.get("lspot_at") or "-").replace("ready at ", ""), mod_cm().get(row, -1)


def spots(names):
    print("the palm at the middle of a spot, then 2 cm right, left, up, down of it: the spot the mod would take (cm: the mod's own distance)")
    for name, item, _ in GUNS:
        if name not in names: continue
        take(item); m = R.hand_map(); R.pup("hold", "village"); time.sleep(1.2)
        s = evp.fresh_state(); rows = [z["id"] for z in s.get("zones", [])]
        print("%s (gun %s) spots: %s" % (name, s.get("gun"), ", ".join("%s r %.0f cm" % (z["id"], 100 * z["r"]) for z in s.get("zones", []))))
        learn(m)
        for row in rows:
            if row in ("mag-hc", "well"): continue      # the same place as "mag"; the well is only for a hand with a magazine in it
            got = [palm_to(m, row, off) for off in ROUND]
            print("   %-10s -> %s" % (row, " | ".join("%s %.0f" % g if g else "(no reading)" for g in got)), flush=True)


RECORD = r"""
-- the drawn hands, the gun's hand target and both controllers, every frame, after the last writer of the arms (LockScene)
P.keep.jump = { on = true, rows = {}, t0 = os.clock() }
if not P.keep.jump_hook then
    P.keep.jump_hook = true
    local function v3(v) return v and string.format("%.5f %.5f %.5f", v.x, v.y, v.z) or "0 0 0" end
    re.on_application_entry("LockScene", function()
        local r = P.keep.jump
        if not (r and r.on) or #r.rows > 4000 then return end
        local tf = re8vr.player and re8vr.player:call("get_Transform"); if not tf then return end
        local a, b = tf:call("getJointByName", "R_Hand"), tf:call("getJointByName", "L_Hand"); if not (a and b) then return end
        local c = vrmod:get_controllers(); local c1, c2 = c[1] and vrmod:get_position(c[1]), c[2] and vrmod:get_position(c[2])
        r.rows[#r.rows + 1] = string.format("%.5f %s %s %s %s", os.clock() - r.t0, v3(a:call("get_Position")), v3(b:call("get_Position")), v3(c1), v3(c2))
    end)
end
return "recording"
"""
STOP = r"""
local r = P.keep.jump; r.on = false; local f = io.open("visceral_re8/neighbour_jump.txt", "w"); f:write(table.concat(r.rows, "\n")); f:close(); return "rows " .. #r.rows
"""


def bolt():
    """every frame of a stroke at the bolt; a jump = the drawn hand moving far in one frame while its controller does not"""
    take(BR.F2); m = R.hand_map(); R.pup("hold", "village"); time.sleep(1.5)
    if not BR.front(m): sys.exit("the left hand did not dock at the front")
    print(probe.run(RECORD).strip()); time.sleep(0.5)
    try: r = BR.stroke(None, "jump")
    finally: print(probe.run(STOP).strip()); R.pup("set", "rg=0", "lt=0", "lg=0")
    rows = [[float(x) for x in l.split()] for l in open(os.path.join(evp.DATA, "neighbour_jump.txt")) if l.strip()]
    dts = sorted(b[0] - a[0] for a, b in zip(rows, rows[1:])); print("%d frames, one every %.1f ms" % (len(rows), 1000 * dts[len(dts) // 2]))
    for k, who in ((1, "right hand"), (4, "left hand")):
        steps = sorted(((100 * evp.dist(b[k:k + 3], a[k:k + 3]), i, 100 * max(evp.dist(b[c:c + 3], a[c:c + 3]) for c in (7, 10))) for i, (a, b) in enumerate(zip(rows, rows[1:]))), reverse=True)
        print("%-10s biggest steps in one frame: %s" % (who, " | ".join("%.2f cm at %.2f s (a controller %.2f)" % (d, rows[i][0], c) for d, i, c in steps[:6])))
        moving = [d for d, i, c in steps if d > 0.05]; print("           frames it moved in: %d; the middle one %.2f cm" % (len(moving), moving[len(moving) // 2] if moving else 0))
    print("the stroke itself:", "PASS" if r["ok"] else "FAIL")


if __name__ == "__main__":
    what = sys.argv[1] if len(sys.argv) > 1 else ""
    if what not in ("spots", "bolt"): sys.exit(__doc__)
    atexit.register(M.put_learned_back, M.keep_learned()); atexit.register(lambda: R.pup("hold", "village"))
    spots(sys.argv[2:] or LONG) if what == "spots" else bolt()
