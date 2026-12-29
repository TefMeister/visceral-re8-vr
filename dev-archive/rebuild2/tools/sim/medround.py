"""medround.py -- F-728 / RE8-351 (2026-12-29): THE MED BOTTLE IN THE HAND, ONLY RT DRINKS IT, by the robot's right hand.
Taken at the right back spot with the LEMI in the hand; RG let go: it stays; RT at full health: refused, it stays; the same spot puts it back;
taken again and a gun drawn: the gun is in the hand, the bottle gone; hurt, taken, RT: one med less, the health full, the hand empty.
    python medround.py [picture.png]     Needs Village in play on the OpenXR Simulator (puppet.py run, robot_boot_slot.sh church-lemi, probe.py in)
and evp.py run. About a minute. The throwaway church save; nothing is ever saved.
"""
import os, sys, time
HERE = os.path.dirname(os.path.abspath(__file__)); sys.path.insert(0, HERE)
import evp, gameshot, playround as T, probe, rackround as R, seconds as S

LOOK = 'local u = re8vr.updater; local mc = u:call("get_playerMeshController") or re8vr.order:call("get_playerMeshController"); local m = mc:get_field("WeaponMesh"); return "MESH " .. (m and m:call("get_GameObject"):call("get_Name") or "none")'
HURT = '''local st = re8vr.status; local h = st:call("get_health") ; local out = "HP " .. tostring(st:call("get_isMaxHealth"))
local hc = re8vr.hit_controller; pcall(function() local c = re8vr.player:call("getComponent(System.Type)", sdk.typeof("app.PlayerStatus")); if c then for _, m in ipairs(c:get_type_definition():get_methods()) do local n = m:get_name(); if n:lower():find("health") then out = out .. " " .. n .. "/" .. m:get_num_params() end end end end)
return out'''

def mesh(): return probe.run(LOOK).split("MESH ")[-1].strip()
def meds(): return int(float(S.count(S.MED) or 0))
def med(): return evp.fresh_state(0.1).get("med") or {}
def full(): return "true" in probe.run('return "HP " .. tostring(re8vr.status:call("get_isMaxHealth"))').split("HP")[-1]
def spot():
    p = os.path.join(evp.DATA, "backspots.txt"); v = [float(x) for x in open(p).read().split()[:4]] if os.path.exists(p) else [22, -62, -30, 15]
    return [v[0] / 100, 1.7 + v[1] / 100, -v[2] / 100]
def grip(at, secs=0.2): T.right(at, 0.5); R.pup("set", "rg=1"); time.sleep(secs); R.pup("set", "rg=0"); time.sleep(0.5); T.right(T.HOLD_R, 0.5); time.sleep(0.4)
def rt(): R.pup("tap", "rt", "0.2"); time.sleep(0.6)
def said(n0): return " / ".join(l[:150] for l in T.log_since(n0, " med:", "med: "))

if __name__ == "__main__":
    try:
        if meds() < 3: S.give(S.MED, 3)
        back = spot(); T.gun(97158149, 1.5); a = meds(); n0 = T.log_len()
        grip(back); T.check(med().get("held") is True and "ri1020" in mesh() and T.name() == "", "RG at the right back spot: the bottle is in the hand (%s), no gun ('%s') | %s" % (mesh(), T.name(), said(n0)))
        if len(sys.argv) > 1: gameshot.grab()[0].save(sys.argv[1])
        time.sleep(2.0); T.check(med().get("held") is True and "ri1020" in mesh() and meds() == a, "RG let go for 3 s: still there, nothing drunk (%d meds)" % meds())
        if full():
            n0 = T.log_len(); rt(); T.check(med().get("held") is True and meds() == a, "RT at full health: refused, it stays | %s" % said(n0))
        n0 = T.log_len(); grip(back); T.check(med().get("held") is False and "ri1020" not in mesh(), "the same spot again: put back (%s) | %s" % (mesh(), said(n0)))
        n0 = T.log_len(); grip(back); ok = med().get("held") is True; S.press(T.spots()[1], 0.12); g = T.name()
        T.check(ok and g != "" and med().get("held") is False and "ri1020" not in mesh(), "taken, then a gun drawn at the right hip: '%s', the bottle gone (%s) | %s" % (g, mesh(), said(n0)))
        print("      hurt:", probe.run('local st = re8vr.status; return "HURT " .. tostring(pcall(function() st:call("set_health", st:call("get_health") * 0.5) end)) .. " full " .. tostring(st:call("get_isMaxHealth"))').split("HURT ")[-1].strip())
        if full(): print("      SKIPPED: the health could not be lowered: the drink is not checked")
        else:
            n0 = T.log_len(); grip(back); b = meds(); rt(); t0 = time.time(); gone = None
            while time.time() - t0 < 7.0 and gone is None:
                if med().get("held") is False: gone = time.time() - t0
                time.sleep(0.2)
            T.check(meds() == b - 1 and full() and gone is not None and "ri1020" not in mesh(), "hurt, RT: meds %d -> %d, full health %s, out of the hand after %s s (%s) | %s" % (b, meds(), full(), "%.1f" % gone if gone else "?", mesh(), said(n0)))
    finally: R.pup("set", "rg=0", "lg=0", "rt=0"); R.pup("hold", "village")
    print("PASS" if not T.bad else "FAIL: %d of the checks" % len(T.bad))
