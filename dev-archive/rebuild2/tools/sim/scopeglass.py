"""scopeglass.py -- RE8-345 (2026-12-29): THE F2 POINTED OUT OF THE WINDOW AND ITS SCOPE LOOKED INTO, plus every camera's lens in numbers.
    python scopeglass.py <picture file> [yaw]      yaw: the rifle turned from the hold, degrees (-30: out of the church window)
Good = ScopeCam2's matrix is its own (20 degrees: 5.67 high), MainCamera's the headset's (0.81), and the world is on the glass.
Needs scope_try.py in, Village in play on the OpenXR Simulator (puppet.py run, probe.py in, robot_boot_slot.sh church-lemi) and evp.py run."""
import os, sys, time
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import evp, gameshot, gunview, playround as T, probe, rackround as R
LENS = '''local s=sdk.call_native_func(sdk.get_native_singleton("via.SceneManager"),sdk.find_type_definition("via.SceneManager"),"get_CurrentScene")
local l=s:call("findComponents(System.Type)",sdk.typeof("via.Camera")) local o={} for i=0,l:get_size()-1 do local c=l:get_element(i) local m=c:call("get_ProjectionMatrix")
o[#o+1]=string.format("%s: asks %.2f degrees, matrix %.3f wide %.3f high, shift %.3f %.3f",c:call("get_GameObject"):call("get_Name"),c:call("get_FOV"),m[0].x,m[1].y,m[2].x,m[2].y) end return table.concat(o,"\\n")'''
yaw = float(sys.argv[2]) if len(sys.argv) > 2 else -30.0
T.gun(4186049118, 2.0); R.pup("set", "wobble=0"); R.pup("hold", "village"); time.sleep(6.0)
print(probe.run(LENS)); print(evp.fresh_state().get("scopelens"))
d = evp.load(); d["fly"] = 1; evp.save(d); time.sleep(1.2); m = evp.room_map()
try:
    R.pup("set", "right=0.08,1.54,-0.27,%.1f,73" % (21 + yaw)); time.sleep(1.0)
    g = evp.fresh_state(0.3)["gun_w"]; p = gunview.gun_point(g, (0, 103, 60)); off = gunview.qrot(g[3:7], [0.0, 0.0, -0.12])
    gunview.look(p, [p[i] + off[i] for i in range(3)], m); time.sleep(1.0); im = gameshot.grab()[0].convert("RGB"); w, h = im.size
    im.crop((w // 4, h // 8, 3 * w // 4, 5 * h // 8)).point(lambda v: min(255, v * 2)).save(sys.argv[1]); print("picture:", os.path.basename(sys.argv[1]))
finally:
    R.pup("set", "wobble=0.002"); R.pup("hold", "village"); evp.head([0.0, 1.7, 0.0, 0.0, 0.0]); time.sleep(0.6); d = evp.load(); d["fly"] = 0; evp.save(d)
