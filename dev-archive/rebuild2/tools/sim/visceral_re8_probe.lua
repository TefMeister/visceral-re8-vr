-- visceral_re8_probe.lua -- DEV ONLY, never part of a build (2026-12-09, the zone spheres that do not show, RE8-107).
-- A small console for a session with no connector in the game: every half second it reads
-- reframework/data/visceral_re8/probe_in.lua; when its text changed, the text is run inside the game's own update
-- ("UpdateMotion", where b178's spheres were made and moved) and whatever it returns goes to probe_out.txt.
-- Helpers for the text: P.find(name), P.comp(go, type), P.props(obj, type), P.dump(name), P.scene().
-- Installed by hand into reframework/autorun for a test run and taken out again after it (tools/sim/probe.py).
local IN, OUT = "visceral_re8/probe_in.lua", "visceral_re8/probe_out.txt"
local EVERY_S = 0.5
local last_t, last_text, runs = 0, nil, 0
P = {}
P.keep = {}          -- things a probe text wants to keep between runs
P.each = nil         -- a function run every UpdateMotion, if a probe text sets one

function P.scene()
    return sdk.call_native_func(sdk.get_native_singleton("via.SceneManager"), sdk.find_type_definition("via.SceneManager"), "get_CurrentScene")
end
function P.find(name)
    local s = P.scene()
    return s and s:call("findGameObject(System.String)", name) or nil
end
function P.comp(go, t)
    return go and go:call("getComponent(System.Type)", sdk.typeof(t)) or nil
end
local PLAIN = { ["System.Boolean"] = true, ["System.Byte"] = true, ["System.Int32"] = true, ["System.UInt32"] = true,
                ["System.Single"] = true, ["System.Int16"] = true, ["System.UInt16"] = true }
-- every plain value a type's zero-argument get_ methods give (true / false, whole numbers, enums): never a box or a mesh
function P.props(obj, tname)
    local td = sdk.find_type_definition(tname)
    local out = {}
    if not (obj and td) then return out end
    for _, m in ipairs(td:get_methods()) do
        local n = m:get_name()
        if n:sub(1, 4) == "get_" and m:get_num_params() == 0 then
            local rt = m:get_return_type()
            local rn = rt and rt:get_full_name() or ""
            local enum = false
            pcall(function() enum = rt:is_a("System.Enum") end)
            if PLAIN[rn] or enum then
                local ok, v = pcall(function() return obj:call(n) end)
                if ok then out[n:sub(5)] = tostring(v) end
            end
        end
    end
    return out
end
local function vec(v) return v and string.format("%.3f %.3f %.3f", v.x, v.y, v.z) or "nil" end
function P.dump(name)
    local go = P.find(name)
    if not go then return name .. ": NOT FOUND\n" end
    local lines = { name .. ":" }
    local function section(title, t)
        local keys = {}
        for k in pairs(t) do keys[#keys + 1] = k end
        table.sort(keys)
        local parts = {}
        for _, k in ipairs(keys) do parts[#parts + 1] = k .. "=" .. t[k] end
        lines[#lines + 1] = "  " .. title .. ": " .. table.concat(parts, " ")
    end
    section("object", P.props(go, "via.GameObject"))
    local xf = go:call("get_Transform")
    if xf then
        local a, b, c
        pcall(function() a = xf:call("get_Position"); b = xf:call("get_LocalScale"); c = xf:call("get_Scale") end)
        lines[#lines + 1] = "  place: " .. vec(a) .. " | local scale " .. vec(b) .. " | scale " .. vec(c)
        section("transform", P.props(xf, "via.Transform"))
    end
    local mesh = P.comp(go, "via.render.Mesh")
    if mesh then
        section("mesh", P.props(mesh, "via.render.Mesh"))
        local has = nil
        pcall(function() has = mesh:call("getMesh") end)
        lines[#lines + 1] = "  mesh resource: " .. tostring(has ~= nil)
    else
        lines[#lines + 1] = "  NO mesh part"
    end
    local folder = nil
    pcall(function() folder = go:call("get_Folder") end)
    local fname = nil
    if folder then pcall(function() fname = folder:call("get_Name") end) end
    lines[#lines + 1] = "  folder: " .. tostring(fname)
    return table.concat(lines, "\n") .. "\n"
end

local function read_all(path)
    local f = io.open(path, "r")
    if not f then return nil end
    local t = f:read("a")
    f:close()
    return t
end

re.on_application_entry("UpdateMotion", function()
    if P.each then pcall(P.each) end
    local now = os.clock()
    if now - last_t < EVERY_S then return end
    last_t = now
    local text = nil
    pcall(function() text = read_all(IN) end)
    if text == nil or text == "" or text == last_text then return end
    last_text = text
    runs = runs + 1
    local result
    local chunk, err = load(text, "probe_in", "t")
    if not chunk then result = "DID NOT COMPILE: " .. tostring(err)
    else
        local ok, r = pcall(chunk)
        result = ok and tostring(r) or ("ERROR: " .. tostring(r))
    end
    local f = io.open(OUT, "w")
    if f then f:write("run " .. runs .. "\n" .. result .. "\n"); f:close() end
    log.info("[visceral-re8-probe] run " .. runs .. ": " .. result:sub(1, 300))
end)
log.info("[visceral-re8-probe] loaded (dev only)")
