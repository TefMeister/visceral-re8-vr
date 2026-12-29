"""crossround.py -- 2026-12-29, F-705 / RE8-343: THE GAME'S OWN WEAPON CROSS, called up by the robot (the D-pad pressed through q_dpad.lua) and looked at.
    python crossround.py [folder for the pictures]
Pictures: before (nothing pressed), held (0.6 s into the press). PASS = the cross came up (the plugin's line, or app.GUIQuickEquip exists) and its layout
is not visible while it is. The verdict on the picture itself is for the eyes: the two are saved side by side with their difference.
Needs Village in play on the OpenXR Simulator (robot_boot_slot.sh church-lemi: probe.py in); the app closed. About 20 s."""
import os, sys, time
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import gameshot, probe, playround as P
from PIL import Image, ImageChops

HERE = os.path.dirname(os.path.abspath(__file__))
OUT = sys.argv[1] if len(sys.argv) > 1 else os.path.join(HERE, "__pycache__")
LOOK = r'''
local gui = sdk.get_managed_singleton("app.GUIManager")
local scene = sdk.call_native_func(sdk.get_native_singleton("via.SceneManager"), sdk.find_type_definition("via.SceneManager"), "get_CurrentScene")
local list = scene:call("findComponents(System.Type)", sdk.typeof("app.GUIQuickEquip"))
local n = list and list:get_size() or 0
if n == 0 then return "CROSS none" end
local c = list:get_element(0); local lay = c:call("get_layoutPanel")
return "CROSS up, layout " .. (lay and (lay:call("get_Name") .. " visible=" .. tostring(lay:call("get_Visible"))) or "none")
'''
def press(what, s): return probe.run(open(os.path.join(HERE, "q_dpad.lua"), encoding="utf-8").read().replace('"LUp" --[[WHAT]], 1.5 --[[S]]', '"%s", %.1f' % (what, s))).strip()

n0 = P.log_len(); a, _ = gameshot.grab(); seen = []
for what in ("LUp", "LRight", "LDown", "LLeft"):
    print(press(what, 2.5)); time.sleep(0.6); b, _ = gameshot.grab(); look = probe.run(LOOK).strip().split("\n")[-1]; print("   ", what, look)
    seen.append((what, look, b)); time.sleep(2.6)
    if "CROSS up" in look: break
print(press("LUp", 0.0))
lines = P.log_since(n0, "crosshide:"); [print("    log: " + l[:200]) for l in lines]
what, look, b = seen[-1]; d = ImageChops.difference(a.convert("RGB"), b.convert("RGB"))
w, h = a.size; s = Image.new("RGB", (w * 3, h)); s.paste(a, (0, 0)); s.paste(b, (w, 0)); s.paste(d.point(lambda v: min(255, v * 4)), (2 * w, 0))
p = os.path.join(OUT, "cross.png"); s.resize((w * 3 // 2, h // 2)).save(p); print("picture: cross.png (before, held, difference x4)")
up = any("CROSS up" in l for _, l, _ in seen) or bool(lines); hidden = up and not any("visible=true" in l for _, l, _ in seen)
print("CROSSROUND " + ("PASS" if hidden else "FAIL: it is up and visible" if up else "NOT PROVEN: the cross never came up")); sys.exit(0 if hidden else 1)
