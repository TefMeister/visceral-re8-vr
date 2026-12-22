-- q_meshes.lua -- TEST ONLY, run through probe.py (2026-12-22, RE8-246 T2): every model the scene has loaded now, by its
-- file path, with its material's path and (for the game's own, long-loaded objects only) its box in cm. The list goes
-- to reframework/data/visceral_re8/meshes_out.txt; the answer is how many. P.keep.want = "word,word" keeps only paths
-- holding one of the words.
local scene = P.scene()
if not scene then return "no scene" end
local list = scene:call("findComponents(System.Type)", sdk.typeof("via.render.Mesh"))
if not list then return "no list" end
local want = {}
for w in string.gmatch(P.keep.want or "", "[^,]+") do want[#want + 1] = w end
local seen, out, n = {}, {}, 0
for _, m in ipairs(list:get_elements()) do
    local ok, path = pcall(function()
        local h = m:call("getMesh")
        return h and h:call("get_ResourcePath") or nil
    end)
    if ok and path and not seen[path] then
        seen[path] = true
        local keep = #want == 0
        local low = string.lower(path)
        for _, w in ipairs(want) do if string.find(low, w, 1, true) then keep = true end end
        if keep then
            local okm, mat = pcall(function() local h = m:call("get_Material"); return h and h:call("get_ResourcePath") or "" end)
            local okb, box = pcall(function()
                local b = m:call("get_ModelLocalAABB")
                local a, c = b.minpos, b.maxpos
                return string.format("%.0f x %.0f x %.0f cm", (c.x - a.x) * 100, (c.y - a.y) * 100, (c.z - a.z) * 100)
            end)
            local go = m:call("get_GameObject")
            out[#out + 1] = path .. " | " .. (okm and mat or "?") .. " | " .. (okb and box or "?") .. " | " .. (go and go:call("get_Name") or "?")
            n = n + 1
        end
    end
end
table.sort(out)
fs.write("visceral_re8/meshes_out.txt", table.concat(out, "\n"))
return n .. " models listed"
