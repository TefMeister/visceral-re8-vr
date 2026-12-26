// crosshide.cpp -- see crosshide.h
#include "crosshide.h"

#include "gunpick.h"

#include <atomic>

namespace vr8::crosshide {

namespace {
std::atomic<void*> g_cross{nullptr};     // the cross the game last updated (the hook's only writes: this and the time)
std::atomic<float> g_seen{-1000.0f};
bool g_hooked = false, g_off = false, g_told = false;
int g_fails = 0;

int pre(int argc, void** argv, REFrameworkTypeDefinitionHandle*, unsigned long long) {
    if (argc >= 2) { g_cross.store(argv[1], std::memory_order_relaxed); g_seen.store(now_s(), std::memory_order_relaxed); }
    return REFRAMEWORK_HOOK_CALL_ORIGINAL;
}
void post(void**, REFrameworkTypeDefinitionHandle, unsigned long long) {}

MO* child(MO* parent, const char* name) {
    MO* ch = nullptr;
    if (!is_managed(parent) || !gunpick::call(parent, "get_Child", {}, &ch)) return nullptr;
    for (int n = 0; is_managed(ch) && n < 64; ++n) {
        MO* nm = nullptr;
        if (gunpick::call(ch, "get_Name", {}, &nm) && read_string(nm) == name) return ch;
        MO* next = nullptr;
        if (!gunpick::call(ch, "get_Next", {}, &next)) return nullptr;
        ch = next;
    }
    return nullptr;
}

// the cross's layout panel, found the way quickcross.cpp found it [measured 2026-10-24 / 2026-12-22: c_layout under c_mode]
MO* layout_of(MO* cross) {
    MO* layout = nullptr, *nm = nullptr;
    if (gunpick::call(cross, "get_layoutPanel", {}, &layout) && is_managed(layout) && gunpick::call(layout, "get_Name", {}, &nm) && read_string(nm) == "c_layout")
        return layout;
    MO* main = nullptr;
    if (gunpick::call(cross, "get_mainPanel", {}, &main) && is_managed(main))
        if (MO* mode = child(main, "c_mode"); mode != nullptr)
            if (MO* l = child(mode, "c_layout"); l != nullptr) return l;
    return is_managed(layout) ? layout : nullptr;
}
} // namespace

void install() {
    if (g_hooked) return;
    g_hooked = true;
    auto* m = API::get()->tdb()->find_method("app.GUIQuickEquip", "onLateUpdate");
    if (m == nullptr) { g_off = true; LOGW("%s crosshide: app.GUIQuickEquip.onLateUpdate NOT FOUND: the game's cross shows as the game draws it", TAG); return; }
    m->add_hook(pre, post, false);
    LOGI("%s crosshide: hooked the quick-slot cross's late update", TAG);
}

void pose() {
    if (g_off || !g_hooked || now_s() - g_seen.load(std::memory_order_relaxed) > SEEN_S) return;
    MO* cross = (MO*)g_cross.load(std::memory_order_relaxed);
    if (!is_managed(cross)) return;
    MO* layout = layout_of(cross);
    if (layout == nullptr) return;
    if (!gunpick::call(layout, "set_Visible", {(void*)(uintptr_t)0})) {
        if (++g_fails >= MAX_FAILS) { g_off = true; LOGW("%s crosshide: set_Visible failed %d times: the game's cross shows as the game draws it for this run", TAG, g_fails); }
        return;
    }
    if (!g_told) { g_told = true; LOGI("%s crosshide: the game's own quick-slot cross is up: its layout is kept out of sight", TAG); }
}

} // namespace vr8::crosshide
