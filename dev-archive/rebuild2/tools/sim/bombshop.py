"""bombshop.py -- RE8-262 (2026-12-25): A TRIGGER LET GO IN THE DUKE'S SHOP THROWS NOTHING. The game is told "the shop is entered" by its
own call (enterShopEvent) and the shop's wall is shown where the robot stands; left again by the game's own calls; no shop data, no OK.
A stand-in: the real shop next to the Duke has not been tried. Run it in a save IN PLAY: in a film nothing can be thrown, so all passes.
    python bombshop.py 1042576120 [picture folder]
  1  RT held, the shop comes up, RT let go in it, the shop closed      the bomb is still in the hand
  2  RT pressed and let go while the shop is up                         still in the hand
  3  the shop closed, RT held and let go                                thrown: the rule works again
Needs Village in play on the OpenXR Simulator (puppet.py run, robot_boot_slot.sh church-lemi, probe.py in before the start) and evp.py run.
"""
import os, sys, time
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import gameshot, playround as T, probe, rackround as R

HASH = 'sdk.find_type_definition("via.murmur_hash"):get_method("calc32"):call(nil, "ShopBg")'
MAKE = '''local gm = sdk.get_managed_singleton("app.GUIManager")
_G.__shop = gm:call("createGUI(System.UInt32, System.Boolean)", %s, true); gm:call("enterShopEvent"); return __shop and "made" or "no handle"''' % HASH
SHOW = '''local d = __shop and __shop:get_field("<driver>k__BackingField"); if d == nil then return "no driver" end
local a, e = pcall(function() d:call("set_drawSuspend", false) end); local b, f = pcall(function() d:call("onShow", true) end)
return "open " .. tostring(a) .. " " .. tostring(b) .. " " .. tostring(e or f or "") .. " suspended " .. tostring(d:call("get_drawSuspend"))'''   # (made and shown in one go threw)
CLOSE = 'local gm = sdk.get_managed_singleton("app.GUIManager"); gm:call("suicideGUIShop"); gm:call("leaveShopEvent"); return "closed"'

def ask(text): r = str(probe.run(text)); print("      " + r.strip().replace("\n", " ")[:150], flush=True); return r

if __name__ == "__main__":
    item = int(sys.argv[1]); folder = sys.argv[2] if len(sys.argv) > 2 else None; T.gun(97158149, 2.5); T.gun(item, 4.0); T.right(T.HOLD_R); it = T.name()
    T.check(it not in ("", "LEMI"), "start: in hand '%s'" % it)
    try:
        R.pup("set", "rt=1"); time.sleep(0.8); ask(MAKE); time.sleep(0.6); T.check("suspended false" in ask(SHOW), "the shop's wall is up"); time.sleep(0.6)
        if folder: os.makedirs(folder, exist_ok=True); gameshot.grab()[0].save(os.path.join(folder, "shop.png"))
        R.pup("set", "rt=0"); ok, w = T.stays(it, 1.5); T.check(ok, "RT let go in the shop: still in the hand: %s" % w)
        if not ok: T.gun(item, 4.0)
        R.pup("tap", "rt", "0.5"); ok, w = T.stays(it, 1.5); T.check(ok, "RT pressed and let go in the shop: still in the hand: %s" % w)
        ask(CLOSE); ok, w = T.stays(it, 1.5); T.check(ok, "the shop closed: still in the hand: %s" % w)
        if not ok: T.gun(item, 4.0)
        R.pup("set", "rt=1"); time.sleep(0.8); R.pup("set", "rt=0"); ok, w = T.stays(it, 3.0); T.check(not ok, "RT held and let go after the shop: thrown (%s)" % w)
    finally: R.pup("set", "rt=0"); ask(CLOSE); T.gun(97158149, 1.0)
    print("PASS" if not T.bad else "FAIL: %d of the checks" % len(T.bad))
