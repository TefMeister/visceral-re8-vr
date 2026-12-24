// menubutton.cpp -- see menubutton.h
#include "menubutton.h"

#include "switches.h"

namespace vr8::menubutton {

namespace {
constexpr uint32_t START = 32768;   // via.hid.GamePadButton, the pad's Start
constexpr int HOLD_FRAMES = 3;
int g_left = 0;
unsigned g_passed = 0;
} // namespace

void frame() {
    if (switches::off("menubutton")) { g_left = 0; return; }
    static Call merged_of("via.hid.GamePad", "get_MergedDevice", 0), last_of("via.hid.GamePad", "get_LastInputDevice", 0);
    static Call button("via.hid.GamePadDevice", "get_Button", 0), set_button("via.hid.GamePadDevice", "set_Button", 1);
    void* pads = API::get()->get_native_singleton("via.hid.GamePad");
    if (pads == nullptr) return;
    MO* merged = merged_of.ptr(pads);
    MO* last = last_of.ptr(pads);
    if (merged == nullptr || last == nullptr || merged == last) return;
    uint32_t m = 0, l = 0;
    if (!button.value(merged, &m, sizeof m) || !button.value(last, &l, sizeof l)) return;
    if ((m & START) != 0 && (l & START) == 0 && g_left == 0) {
        g_left = HOLD_FRAMES;
        if (g_passed++ < 20) LOGI("%s menubutton: the menu press passed on to the pad the game reads (%u)", TAG, g_passed);
    }
    if (g_left <= 0) return;
    --g_left;
    set_button.ptr(last, {(void*)(uintptr_t)(l | START)});
}

} // namespace vr8::menubutton
