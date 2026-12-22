// quickcross.cpp -- see quickcross.h
#include "quickcross.h"

#include "gunpick.h"
#include "jointwriter.h"

#include <atomic>

namespace vr8::quickcross {

namespace {
struct Slot { const char* panel; const char* key; float x, y; const wchar_t* label; };
// x right, y down, as the GUI counts
constexpr Slot LAYOUT[4] = {
    {"c_top",    "m_key_T",  RX, -RY, L"RIGHT SHOULDER"},
    {"c_right",  "m_key_R",  RX,  RY, L"RIGHT HIP"},
    {"c_bottom", "m_key_B", -RX,  RY, L"LEFT HIP"},
    {"c_left",   "m_key_L", -RX, -RY, L"LEFT SHOULDER"},
};

std::atomic<void*> g_cross{nullptr};     // the cross the game last updated (the hook's only writes: this and the time)
std::atomic<float> g_seen{-1000.0f};
bool g_hooked = false, g_off = false, g_told = false;
int g_fails = 0;

int pre(int argc, void** argv, REFrameworkTypeDefinitionHandle*, unsigned long long) {
    if (argc >= 2) { g_cross.store(argv[1], std::memory_order_relaxed); g_seen.store(now_s(), std::memory_order_relaxed); }
    return REFRAMEWORK_HOOK_CALL_ORIGINAL;
}
void post(void**, REFrameworkTypeDefinitionHandle, unsigned long long) {}

bool fail(const char* what) {
    if (++g_fails >= MAX_FAILS && !g_off) {
        g_off = true;
        LOGW("%s quickcross: %s failed %d times: the cross stays as the game draws it for this run", TAG, what, g_fails);
    }
    return false;
}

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

bool place(MO* o, float x, float y) {
    return jointwriter::place_gui_now(o, x, y) || fail("the position");
}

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
    if (m == nullptr) { g_off = true; LOGW("%s quickcross: app.GUIQuickEquip.onLateUpdate NOT FOUND: the cross stays as the game draws it", TAG); return; }
    m->add_hook(pre, post, false);
    LOGI("%s quickcross: hooked the quick-slot cross's late update", TAG);
}

void pose() {
    if (g_off || !g_hooked || now_s() - g_seen.load(std::memory_order_relaxed) > SEEN_S) return;
    MO* cross = (MO*)g_cross.load(std::memory_order_relaxed);
    if (!is_managed(cross)) return;
    MO* layout = layout_of(cross);
    if (layout == nullptr) return;
    if (!place(layout, CENTER_X, CENTER_Y)) return;
    int panels = 0, labels = 0;
    for (const Slot& s : LAYOUT) {
        if (MO* p = child(layout, s.panel); p != nullptr && place(p, s.x, s.y)) ++panels;
        if (g_off) return;
        if (MO* t = child(layout, s.key); t != nullptr) {
            float one[4] = {1.0f, 1.0f, 1.0f, 0.0f};
            const bool ok = (gunpick::call(t, "set_Message", {(void*)managed_string(s.label)}) || fail("set_Message"))
                         && place(t, s.x, s.y + (s.y < 0.0f ? -LABEL_DY : LABEL_DY))
                         && (gunpick::call(t, "set_Scale", {(void*)one}) || fail("set_Scale"))
                         && (gunpick::call(t, "set_Visible", {(void*)(uintptr_t)1}) || fail("set_Visible"));
            if (ok) ++labels;
            if (g_off) return;
        }
    }
    if (!g_told) { g_told = true; LOGI("%s quickcross: the cross drawn as the four holster points (%d of 4 slot panels, %d of 4 labels)", TAG, panels, labels); }
}

} // namespace vr8::quickcross
