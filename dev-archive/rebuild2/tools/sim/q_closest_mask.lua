-- q_closest.lua (probe.py file): RE8-164 (2026-12-16): what do closestSphere and castSphere REPORT? At the left index
-- fingertip: the nearest surface to balls of three sizes on a few layers (place, normal, Distance, TimeOfImpact, whose
-- collider), and what a swept ball touches first (whose collider) on each of those layers. Changes nothing.
local LAYERS = ...   -- none given: the list below
local sys = sdk.get_native_singleton("via.physics.System")
local td = sdk.find_type_definition("via.physics.System")
local m_sphere = td:get_method("castSphere(via.Sphere, via.vec3, via.vec3, via.physics.FilterInfo, via.physics.ShapeCastResult)")
local m_closest = td:get_method("closestSphere(via.Sphere, System.UInt32, via.physics.FilterInfo, via.physics.ShapeClosestResult)")
local tf = re8vr.player:call("get_Transform")
local p = tf:call("getJointByName", "L_IndexF3"):call("get_Position")
local cast_res = sdk.create_instance("via.physics.ShapeCastResult"):add_ref()
local close_res = sdk.create_instance("via.physics.ShapeClosestResult"):add_ref()
local function ball(x, y, z, r) local s = ValueType.new(sdk.find_type_definition("via.Sphere")); s:write_float(0, x); s:write_float(4, y); s:write_float(8, z); s:write_float(12, r); return s end
local function who(res, i)
  local ok, n = pcall(function() local col = res:call("getContactCollidable(System.UInt32)", i); return col:call("get_GameObject"):call("get_Name") .. "(L" .. tostring(col:call("get_FilterInfo"):call("get_Layer")) .. ")" end)
  return ok and n or "?"
end
local out = { string.format("fingertip %.2f %.2f %.2f", p.x, p.y, p.z) }
for _, layer in ipairs({ 1, 2, 4, 11, 12, 22, 23 }) do
  local f = sdk.create_instance("via.physics.FilterInfo"):add_ref(); f:call("set_Group", 0); f:call("set_MaskBits", 0xFFFFFFFF & ~1); f:call("set_Layer", layer)
  for _, rad in ipairs({ 0.05, 1.00 }) do
    close_res:call("clear")
    m_closest:call(sys, ball(p.x, p.y, p.z, rad), 0, f, close_res)
    local n = close_res:call("get_NumContactPoints") or 0
    if n > 0 then
      local c = close_res:call("getContactPoint(System.UInt32)", 0)
      local cp, cn = c:get_field("Position"), c:get_field("Normal")
      out[#out + 1] = string.format("closest L%d r=%.2f: %d contact(s); first %.1f cm from the tip, normal %.2f %.2f %.2f, Distance %.3f, Time %.3f, %s", layer, rad, n,
        math.sqrt((cp.x - p.x) ^ 2 + (cp.y - p.y) ^ 2 + (cp.z - p.z) ^ 2) * 100, cn.x, cn.y, cn.z, c:get_field("Distance"), c:get_field("TimeOfImpact"), who(close_res, 0))
    else out[#out + 1] = string.format("closest L%d r=%.2f: none", layer, rad) end
  end
  cast_res:call("clear")
  m_sphere:call(sys, ball(0, 0, 0, 0.008), p, Vector3f.new(p.x, p.y - 2.5, p.z), f, cast_res)
  local n = cast_res:call("get_NumContactPoints") or 0
  if n > 0 then
    local c = cast_res:call("getContactPoint(System.UInt32)", 0)
    out[#out + 1] = string.format("sweep down L%d: %d contact(s); first %.2f m down, Distance %.3f, Time %.3f, %s", layer, n, p.y - c:get_field("Position").y, c:get_field("Distance"), c:get_field("TimeOfImpact"), who(cast_res, 0))
  else out[#out + 1] = string.format("sweep down L%d: none", layer) end
end
return table.concat(out, " | ")
