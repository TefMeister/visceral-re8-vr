-- q_layers.lua (probe.py file): RE8-164 (2026-12-16): what does a test on each of the game's collision layers SEE
-- from the hands? Rays (all hits) from the left index fingertip: six ways out (3 m), to the gun, to the chest, to the
-- right hand. Per layer: the names of the things hit. Also the game's own layer names with their numbers. Changes nothing.
local sys = sdk.get_native_singleton("via.physics.System")
local m_ray = sdk.find_type_definition("via.physics.System"):get_method("castRay(via.physics.CastRayQuery, via.physics.CastRayResult)")
local tf = re8vr.player:call("get_Transform")
local function jp(n) local j = tf:call("getJointByName", n); return j and j:call("get_Position") end
local p = jp("L_IndexF3")
local out = {}
local layers = {}
local ok, statics = pcall(function() return require("utility/Statics").generate("app.CollisionManager.Layer") end)
if ok and statics then for k, v in pairs(statics) do if type(v) == "number" then layers[#layers + 1] = { k, v } end end end
table.sort(layers, function(a, b) return a[2] < b[2] end)
local names = {}
for _, l in ipairs(layers) do names[#names + 1] = l[1] .. "=" .. l[2] end
out[#out + 1] = "layers: " .. table.concat(names, " ")
local ends = { { "down", Vector3f.new(p.x, p.y - 3, p.z) }, { "up", Vector3f.new(p.x, p.y + 3, p.z) }, { "x+", Vector3f.new(p.x + 3, p.y, p.z) }, { "x-", Vector3f.new(p.x - 3, p.y, p.z) },
               { "z+", Vector3f.new(p.x, p.y, p.z + 3) }, { "z-", Vector3f.new(p.x, p.y, p.z - 3) } }
local rh, chest = jp("R_Hand"), jp("Chest") or jp("Spine2") or jp("Spine_2")
if rh then ends[#ends + 1] = { "to the right hand", rh } end
if chest then ends[#ends + 1] = { "to the chest", chest } end
local q = sdk.create_instance("via.physics.CastRayQuery"):add_ref(); local r = sdk.create_instance("via.physics.CastRayResult"):add_ref()
local function name_of(i)
  local okc, col = pcall(function() return r:call("getContactCollidable(System.UInt32)", i) end)
  if not okc or not col then return "?" end
  local okg, go = pcall(function() return col:call("get_GameObject") end)
  if not okg or not go then return "?" end
  local n = go:call("get_Name") or "?"
  local okl, fi = pcall(function() return col:call("get_FilterInfo") end)
  if okl and fi then n = n .. "(L" .. tostring(fi:call("get_Layer")) .. ")" end
  return n
end
for _, l in ipairs(layers) do
  local seen, list, total = {}, {}, 0
  for _, e in ipairs(ends) do
    q:call("setRay(via.vec3, via.vec3)", p, e[2]); q:call("clearOptions"); q:call("enableAllHits"); q:call("enableNearSort")
    local fi = q:call("get_FilterInfo"); fi:call("set_Group", 0); fi:call("set_MaskBits", 0xFFFFFFFF); fi:call("set_Layer", l[2]); q:call("set_FilterInfo", fi)
    m_ray:call(sys, q, r)
    local n = r:call("get_NumContactPoints") or 0
    total = total + n
    for i = 0, math.min(n, 6) - 1 do
      local nm = name_of(i)
      if not seen[nm] and #list < 9 then seen[nm] = true; list[#list + 1] = nm end
    end
  end
  if total > 0 then out[#out + 1] = l[1] .. "=" .. l[2] .. ": " .. total .. " hits: " .. table.concat(list, ", ") end
end
return table.concat(out, " | ")
