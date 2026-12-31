-- re8_give_items.lua -- Resident Evil Village: weapons, ammo and items into the player's case on demand. FOR TESTING ONLY.
-- From Visceral RE8 (github.com/TefMeister/visceral-re8-vr). No other file is needed; works flat and in VR.
--
-- An AI (or a person) writes commands into   reframework/data/re8_give.txt
-- and reads the answer from                  reframework/data/re8_give_result.txt
-- The file is looked at twice a second and runs once each time its text CHANGES. To run the same commands again, change
-- the first line (a "# ..." remark with a number that goes up is easiest). Text that was already in the file when the
-- scripts started is not run. One command a line:
--     give <what> [count]     a name from ITEMS below, a short name like ri3046, or an item number
--     hold <what>             gives the weapon if it is missing, then puts it in the player's hand
--     guns                    every story gun that is not owned yet
--     ammo                    a stack of every kind of ammo
--     bigger                  the case one size bigger (the game's own upgrade), for when something does not fit
--     list                    everything in the case now
-- The full explanation is in "FOR THE AI.md", next to the README.
local TAG, IN, OUT = "[re8-give]", "re8_give.txt", "re8_give_result.txt"
if reframework:get_game_name() ~= "re8" then return end

-- name, item number, short name, how many "guns" / "ammo" give (0 = not part of those two).
-- An item's number is murmur3_32 of its short name in UTF-16LE, seed 0xFFFFFFFF.
local ITEMS = {
    { "lemi", 97158149, "ri3046", 1 }, { "m1911", 2735256250, "ri3040", 1 }, { "v61", 1157345091, "ri3047", 1 },
    { "usm-ai", 3132227914, "ri3124", 1 }, { "samurai-edge", 949611560, "ri3122", 1 }, { "stake", 3875003266, "ri3050", 1 },
    { "wolfsbane", 331140406, "ri3008", 1 }, { "handcannon", 634755339, "ri3116", 1 }, { "m1897", 2838037082, "ri3036", 1 },
    { "w870", 738899953, "ri3021", 1 }, { "syg-12", 241847407, "ri3048", 1 }, { "f2-rifle", 4186049118, "ri3042", 1 },
    { "wcx", 3003110346, "ri3049", 1 }, { "dragoon", 2146816802, "ri3125", 1 }, { "gm79", 2576167331, "ri3023", 1 },
    { "rocket-pistol", 2545563073, "ri3115", 1 },
    { "handgun-ammo", 1179972000, "ri2010", 60 }, { "shotgun-ammo", 1731811000, "ri2020", 30 },
    { "sniper-ammo", 3919597625, "ri2040", 30 }, { "rifle-ammo", 3188868396, "ri2041", 60 },
    { "magnum-ammo", 2182652875, "ri2043", 30 }, { "rocket-pistol-ammo", 2275184395, "ri2050", 12 },
    { "explosive-rounds", 1927571624, "ri2042", 6 }, { "flash-rounds", 1583016682, "ri2030", 6 },
    { "first-aid-med", 1429493426, "ri1020", 0 }, { "pipe-bomb", 1042576120, "ri3044", 0 }, { "mine", 3213662355, "ri3051", 0 },
    { "flashbang", 1131327709, "ri3058", 0 },
}
local CREATE = "createItemCore(System.UInt32, System.Int32, System.UInt32, System.Int32)"
local ADD = "addItem(app.ItemCore.InstanceWork, System.Boolean, System.Boolean, System.Boolean)"
local TOTAL = "getTotalStackSize(System.UInt32, System.Boolean, System.Boolean)"

local by_name, by_id = {}, {}
for _, it in ipairs(ITEMS) do by_name[it[1]] = it[2]; by_name[it[3]] = it[2]; by_id[it[2]] = it[1] end

local function short_name_number(s)   -- murmur3_32 over UTF-16LE (plain ASCII names only), seed 0xFFFFFFFF
    local b = {}
    for i = 1, #s do b[#b + 1] = s:byte(i); b[#b + 1] = 0 end
    local M, h, n = 0xFFFFFFFF, 0xFFFFFFFF, #b
    local function rot(x, r) return ((x << r) | (x >> (32 - r))) & M end
    local function mix(k) k = (k * 0xCC9E2D51) & M; k = rot(k, 15); return (k * 0x1B873593) & M end
    local whole = n - n % 4
    for i = 1, whole, 4 do
        h = h ~ mix(b[i] | (b[i + 1] << 8) | (b[i + 2] << 16) | (b[i + 3] << 24))
        h = (rot(h, 13) * 5 + 0xE6546B64) & M
    end
    if n % 4 == 2 then h = h ~ mix(b[whole + 1] | (b[whole + 2] << 8)) end
    h = h ~ n
    h = h ~ (h >> 16); h = (h * 0x85EBCA6B) & M
    h = h ~ (h >> 13); h = (h * 0xC2B2AE35) & M
    return h ~ (h >> 16)
end

local function number_of(what)
    what = what:lower()
    if by_name[what] then return by_name[what] end
    if what:match("^ri%d%d%d%d$") then return short_name_number(what) end
    local n = math.tointeger(tonumber(what))
    return n and n > 0 and n <= 0xFFFFFFFF and n or nil
end
local function label(id) return (by_id[id] or "item") .. " (" .. id .. ")" end

local NO_SAVE = "FAILED: nobody is in play; load a save first"
local function updater()   -- the player's own updater; nil when nobody is in play
    local props = sdk.get_managed_singleton("app.PropsManager")
    local player = props and props:call("get_Player") or nil
    for _, t in ipairs({ "app.PlayerUpdaterFPS", "app.PlayerUpdaterPl2001FPS" }) do   -- Ethan, Chris
        local ok, up = pcall(function() return player:call("getComponent(System.Type)", sdk.typeof(t)) end)
        if ok and up then return up end
    end
end
local MENUS = { ["app.GUITitle"] = true, ["app.GUIMainMenu"] = true }
local function case()   -- the main menu has an inventory too, but what goes into that one is gone once a save loads
    local gui = sdk.get_managed_singleton("app.GUIManager")
    local top = gui and (gui:get_field("<exclusiveTarget>k__BackingField") or gui:get_field("exclusiveTarget")) or nil
    if top and MENUS[top:get_type_definition():get_full_name()] then return nil, nil end
    local im = sdk.get_managed_singleton("app.InventoryManager")
    return im, im and updater() and im:call("get_activeInventory") or nil
end
local function owned(inv, id) return inv:call(TOTAL, id, false, false) or 0 end

local function find(inv, id)
    local l = inv:call("findItems", id, false, false)
    local it = l and l:call("get_Count") > 0 and l:call("get_Item", 0) or nil
    if it and not it:get_type_definition():is_a("app.ItemCore") then it = it:get_field("<Item>k__BackingField") or it:get_field("Item") or it end
    return it
end

local function give(id, count)
    local im, inv = case()
    if not inv then return NO_SAVE end
    local before = owned(inv, id)
    if before > 0 and find(inv, id):get_type_definition():get_full_name() == "app.WeaponGunCore" then return "OK: " .. label(id) .. ", already owned" end
    local core = im:call(CREATE, id, count, 0, 0)
    local work = core and core:call("get_work") or nil
    if not work then return "FAILED: the game made no item from number " .. id end
    inv:call(ADD, work, false, true, true)     -- (work, isSafety, isCheckSlot, canIntegrate): a free place in the case, stacks merged
    local after = owned(inv, id)               -- isCheckSlot false would pile everything up in the first cell
    if after <= before then return "FAILED: no room in the case for " .. label(id) .. ", had " .. before .. "; use 'bigger' or make room" end
    local short = after - before < count and " (only " .. (after - before) .. " fitted)" or ""
    return string.format("OK: %s, had %d, now %d%s", label(id), before, after, short)
end

local function bigger()
    local _, inv = case()
    if not inv then return NO_SAVE end
    local was = inv:call("getMaxSlotCount")
    inv:call("addExtendLevel")
    local now = inv:call("getMaxSlotCount")
    return now > was and string.format("OK: the case had %d cells, now %d", was, now) or "OK: the case is at its biggest already, " .. was .. " cells"
end

local function hold(id)
    local _, inv = case()
    if not inv then return NO_SAVE end
    local said = ""
    if owned(inv, id) == 0 and not find(inv, id) then said = give(id, 1) .. "; " end
    local item = find(inv, id)
    if not item then return said .. "FAILED: not in the case" end
    if not item:get_type_definition():get_full_name():find("^app%.Weapon") then return said .. "FAILED: " .. label(id) .. " is not a weapon, it cannot be held" end
    local up = updater()
    local change = up and up:call("get_playerWeaponChange") or nil
    if not change then return said .. "FAILED: no player to give it to" end
    change:call("set_RequestedItem", item)
    change:call("equipWeapon", item, true)        -- set_RequestedItem alone does nothing
    return said .. "OK: asked for " .. label(id) .. " in the hand (it takes a few seconds)"
end

local function list()
    local _, inv = case()
    if not inv then return NO_SAVE end
    local items = inv:get_field("<items>k__BackingField")
    local arr, out = items and items:call("ToArray") or nil, {}
    for _, it in ipairs(arr and arr:get_elements() or {}) do
        local w = it:call("get_work")
        if w then
            out[#out + 1] = string.format("  %s x%s  %s%s", label(w:call("get_itemID")), tostring(w:call("get_stackSize")), it:get_type_definition():get_full_name(),
                w:call("get_slotNo") < 0 and "  (loaded in a gun)" or "")
        end
    end
    return "OK: " .. #out .. " in the case\n" .. table.concat(out, "\n")
end

local function set_of(first, last)   -- "guns" and "ammo": rows of ITEMS by their short name's number
    local out = {}
    for _, it in ipairs(ITEMS) do
        local n = tonumber(it[3]:sub(3))
        if it[4] > 0 and n >= first and n <= last then
            out[#out + 1] = give(it[2], it[4])
        end
    end
    return table.concat(out, "\n")
end

local function command(line)
    local verb, what, count = line:match("^(%S+)%s*(%S*)%s*(%S*)")
    verb = verb:lower()
    if verb == "list" then return list() end
    if verb == "guns" then return set_of(3000, 3999) end
    if verb == "ammo" then return set_of(2000, 2999) end
    if verb == "bigger" then return bigger() end
    if verb ~= "give" and verb ~= "hold" then return "FAILED: unknown command '" .. verb .. "' (give, hold, guns, ammo, bigger, list)" end
    local id = number_of(what)
    if not id then return "FAILED: unknown item '" .. what .. "'" end
    if verb == "hold" then return hold(id) end
    return give(id, math.max(1, math.tointeger(tonumber(count)) or 1))
end

local function run(text)
    local out = {}
    for line in text:gmatch("[^\r\n]+") do
        line = line:gsub("#.*$", ""):gsub("^%s+", ""):gsub("%s+$", "")
        if line ~= "" then
            local ok, r = pcall(command, line)
            out[#out + 1] = "> " .. line .. "\n" .. (ok and r or ("FAILED: " .. tostring(r)))
        end
    end
    return table.concat(out, "\n")
end

local function read_all(path)
    local f = io.open(path, "r")   -- REFramework keeps io inside reframework/data
    if not f then return nil end
    local t = f:read("a"); f:close()
    return t
end
local seen, last, said = read_all(IN), 0, "nothing given yet"
local function answer(text)
    said = text
    local f = io.open(OUT, "w")
    if f then f:write(text, "\n"); f:close() end
    log.info(TAG .. " " .. text)
end

re.on_application_entry("UpdateBehavior", function()   -- inside the game's own update, where the item calls belong
    local now = os.clock()
    if now - last < 0.5 then return end
    last = now
    local text = read_all(IN)
    if text == nil or text == "" or text == seen then return end
    seen = text
    answer((text:match("^[^\r\n]*") or "") .. "\n" .. run(text))   -- the first line comes back, so the asker knows which text was answered
end)

re.on_draw_ui(function()
    if not imgui.tree_node("RE8: give items (testing only)") then return end
    if imgui.button("Every gun") then answer(run("guns")) end
    imgui.same_line()
    if imgui.button("Ammo") then answer(run("ammo")) end
    imgui.same_line()
    if imgui.button("Bigger case") then answer(run("bigger")) end
    imgui.text(said)
    imgui.tree_pop()
end)
log.info(TAG .. " ready: commands go into reframework/data/" .. IN)
