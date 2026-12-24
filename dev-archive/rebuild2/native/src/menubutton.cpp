// menubutton.cpp -- see menubutton.h
#include "menubutton.h"

#include "switches.h"

namespace vr8::menubutton {

namespace {
constexpr uint32_t START = 32768;   // via.hid.GamePadButton, the pad's Start
constexpr int HOLD_FRAMES = 3;
int g_left = 0;
bool g_was = false;
unsigned g_passed = 0;

MO* device(const char* which) {     // "get_MergedDevice" / "get_LastInputDevice"
    static Call merged("via.hid.GamePad", "get_MergedDevice", 0), last("via.hid.GamePad", "get_LastInputDevice", 0);
    void* pads = API::get()->get_native_singleton("via.hid.GamePad");
    return pads == nullptr ? nullptr : which[4] == 'M' ? merged.ptr(pads) : last.ptr(pads);
}

bool buttons(MO* pad, uint32_t& out) {
    static Call button("via.hid.GamePadDevice", "get_Button", 0);
    return pad != nullptr && button.value(pad, &out, sizeof out);
}
} // namespace

void hid() {
    if (switches::off("menubutton")) { g_left = 0; g_was = false; return; }
    uint32_t b = 0;
    const bool start = buttons(device("get_MergedDevice"), b) && (b & START) != 0;
    if (start && !g_was) {
        g_left = HOLD_FRAMES;
        if (g_passed++ < 20) LOGI("%s menubutton: the menu press passed on to the pad the game reads (%u)", TAG, g_passed);
    }
    g_was = start;
}

void frame() {
    if (g_left <= 0) return;
    --g_left;
    static Call set_button("via.hid.GamePadDevice", "set_Button", 1);
    MO* pad = device("get_LastInputDevice");
    uint32_t b = 0;
    if (buttons(pad, b)) set_button.ptr(pad, {(void*)(uintptr_t)(b | START)});
}

} // namespace vr8::menubutton
