// padpress.cpp -- see padpress.h
#include "padpress.h"

#include "base.h"
#include "bridge.h"

namespace vr8::padpress {

namespace {
Button g_button = Button::NONE;
float g_until = -1.0f;
int g_frames = 0;
} // namespace

void press(Button b) {
    g_button = b;
    g_until = now_s() + PRESS_S;
    g_frames = PRESS_FRAMES;
    LOGI("%s padpress: the game's %s button pressed", TAG, b == Button::HEAL ? "heal" : "map / journal");
}

void frame() {
    if (g_button != Button::NONE && g_frames <= 0 && now_s() >= g_until) g_button = Button::NONE;
    if (g_frames > 0) --g_frames;
    bridge::write(bridge::S_PRESS, (float)(int)g_button);
}

void let_go() {
    g_button = Button::NONE;
    bridge::write(bridge::S_PRESS, 0.0f);
}

} // namespace vr8::padpress
