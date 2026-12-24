"""potround.py -- RE8-251 / RE8-252 / RE8-223 shape B (2026-12-24): NO ROUND IS EVER LOST OR TURNED INTO ANOTHER KIND.
Counts, for each kind of ammo, the carried rounds plus the rounds in every gun of that kind in the case. With shape B the
rounds of a dropped magazine and the rounds that wait for a rack are in the carried ammo, so that sum must stay the same
through any reload. Only a shot lowers it: rackround.py fires exactly one at its end, and that one is counted here.

    python potround.py                  the whole round: M1911, LEMI, SYG-12 (about 4 minutes)
    python potround.py count            only the counts
    python potround.py due              leave the M1911 with a rack due (then save, load, `count` and rackdue.py after)
Needs Village in play on the OpenXR Simulator, probe.py in BEFORE the game started, puppet.py run and evp.py run.
"""
import json, os, subprocess, sys, time
HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
import evp, probe, maground as M, rackround as R, rackdue

GUNS = {n: i for n, i, _ in M.GUNS if n in ("M1911", "LEMI", "SYG-12")}
KIND = {}
LUA = """
local im = sdk.get_managed_singleton("app.InventoryManager"); local inv = im and im:call("get_activeInventory")
if not inv then return "no inventory" end
local out = {}
for name, id in pairs({ %s }) do
  local list = inv:call("findItems", id, false, false)
  local item = list and list:call("get_Count") > 0 and list:call("get_Item", 0) or nil
  if item then
    if not item:get_type_definition():is_a("app.ItemCore") then item = item:get_field("<Item>k__BackingField") or item:get_field("Item") or item end
    local w = item:call("get_work"); local kind = item:call("getBulletItemID")
    if (kind or 0) == 0 then kind = w:call("get_includeItemID") end
    out[#out + 1] = string.format('"%%s":[%%d,%%d,%%d]', name, kind, w:call("get_includeStackSize"), inv:call("getTotalStackSize(System.UInt32, System.Boolean, System.Boolean)", kind, false, false))
  end
end
return "{" .. table.concat(out, ",") .. "}"
""" % ", ".join('["%s"] = %d' % g for g in GUNS.items())


def count(say=""):
    """{kind: total}, printed: every gun's loaded rounds and its kind's carried rounds"""
    global KIND
    text = probe.run(LUA)
    try: d = json.loads(text[text.index("{"): text.rindex("}") + 1])
    except Exception: sys.exit("no counts: " + text[:300])
    total, KIND = {}, {n: v[0] for n, v in d.items()}
    for kind, loaded, carried in d.values(): total.setdefault(kind, carried); total[kind] += loaded
    print("%-46s %s | sums %s" % (say, "  ".join("%s %d (+%d)" % (n, v[1], v[2]) for n, v in sorted(d.items())), total), flush=True)
    return total


def gun(name):
    d = evp.load(); M.say(cmd="gun:%d" % GUNS[name], cmd_seq=int(d.get("cmd_seq", 0)) + 1, puppet=0, lg=0, zone="", pose=None)
    R.pup("hold", "village"); time.sleep(6)


def rack(name, *more):
    r = subprocess.run([sys.executable, os.path.join(HERE, "rackround.py"), name, *more], capture_output=True, text=True)
    print("   rackround %s: %s" % (name, (r.stdout.strip().splitlines() or ["nothing"])[-1]), flush=True)


def drop(name):
    gun(name); R.glide([-0.35, 1.25, -0.25], 0.5); R.pup("tap", "b", "0.12"); time.sleep(3.0)


def in_the_palm(name):
    """the seated magazine out onto the hand under it, and there it stays"""
    gun(name); m = R.hand_map(); R.pup("hold", "village"); time.sleep(1.5)
    z, _ = R.zone_room(m, "mag"); hand = list(z); R.glide(hand, 0.8)
    for _ in range(10):
        s = evp.fresh_state(); z = next(z for z in s["zones"] if z["id"] == "mag")
        if evp.dist(s["lhand_w"][:3], z["w"]) < z["r"] * 0.5: break
        hr, zr = evp.to_room(m, s["lhand_w"][:3]), evp.to_room(m, z["w"])
        hand = [hand[k] + 1.6 * (zr[k] - hr[k]) for k in range(3)]; R.glide(hand, 0.5)
    R.pup("set", "lg=1"); time.sleep(0.8); R.pup("tap", "b", "0.12"); time.sleep(0.8)
    hand[1] -= 0.15; R.glide(hand, 0.6)
    print("   the magazine is", {2: "in the hand"}.get(evp.fresh_state().get("mag"), "NOT in the hand (%s)" % evp.fresh_state().get("mag")), flush=True)


if __name__ == "__main__":
    what = sys.argv[1] if len(sys.argv) > 1 else "all"
    if what == "count": count("now"); sys.exit()
    kept = M.keep_learned()
    try:
        if what == "due": count("before"); rackdue.due("M1911"); count("a rack due"); sys.exit()
        for n in GUNS: gun(n)
        rack("LEMI", "empty"); bad = []
        first = count("all three in the case, the LEMI racked")
        want = dict(first)
        def step(say, shot=None):
            if shot: want[KIND[shot]] -= 1        # rackround's own shot
            t = count(say)
            if t != want: bad.append("%s (%s, not %s)" % (say, t, want)); want.update(t)
        rack("M1911"); step("the M1911 filled, racked, one shot", "M1911")
        drop("M1911"); step("the M1911's magazine dropped")
        drop("LEMI"); step("the LEMI's magazine dropped")
        rack("SYG-12"); step("the SYG-12 filled, racked, one shot", "SYG-12")
        rack("LEMI"); step("the LEMI filled, racked, one shot", "LEMI")
        in_the_palm("LEMI"); gun("SYG-12"); R.pup("set", "lg=0"); time.sleep(2.0); step("LEMI put away, its magazine in the palm")
        print("PASS: every sum stayed" if not bad else "FAIL: a sum changed at: " + "; ".join(bad))
    finally:
        R.pup("set", "lg=0"); M.put_learned_back(kept)
