-- q_medhold.lua -- 2026-12-29 (F-728): the med's own bottle put into the right hand, the calls praydog's gesture makes. MODE: take / look / back / use
local mode = "MODE"
local function tn(o) return o and o:get_type_definition():get_full_name() or "nil" end
local inv = sdk.get_managed_singleton("app.InventoryManager"):call("get_activeInventory")
local list = inv:call("get_items"):get_field("mItems")
local med
for i = 0, list:get_size() - 1 do local it = list:get_element(i); if it and it:get_type_definition():is_a("app.MedicineCore") then med = it; break end end
if not med then return "NO MED" end
local up = re8vr.updater
local wc = up:call("get_playerWeaponChange")
local eq = up:call("get_equipController") or (re8vr.order and re8vr.order:call("get_equipController"))
local owner = med:call("get_owner")
local out = { "med " .. tn(med), "owner " .. owner:call("get_Name"), "eq " .. tn(eq) }
if mode == "take" then med:call("setActive", true); wc:call("removeWeaponWithNoAction"); eq:call("equipObject", owner)
elseif mode == "back" then wc:call("removeWeaponWithNoAction"); med:call("setActive", false)
elseif mode == "use" then wc:call("requestUseItem", med, false, false) end
local mc = up:call("get_playerMeshController") or (re8vr.order and re8vr.order:call("get_playerMeshController"))
local wm = mc and mc:get_field("WeaponMesh")
local tr = owner:call("get_Transform"); local p, q = tr:call("get_LocalPosition"), tr:call("get_LocalRotation"); local par = tr:call("get_Parent")
out[#out + 1] = "weapon mesh of " .. (wm and wm:call("get_GameObject"):call("get_Name") or "nil")
out[#out + 1] = string.format("local %.3f %.3f %.3f | %.3f %.3f %.3f %.3f", p.x, p.y, p.z, q.w, q.x, q.y, q.z)
out[#out + 1] = "parent " .. (par and par:call("get_GameObject"):call("get_Name") or "nil") .. " joint " .. tostring(tr:call("get_ParentJoint"))
out[#out + 1] = "draw " .. tostring(owner:call("get_DrawSelf")) .. " upd " .. tostring(owner:call("get_UpdateSelf"))
out[#out + 1] = "using " .. tostring(med:get_field("usingEffect")) .. " isUsable " .. tostring(med:call("isUsable", re8vr.player))
return table.concat(out, " ; ")
