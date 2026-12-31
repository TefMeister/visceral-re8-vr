// bbutton.cpp -- see bbutton.h
#include "bbutton.h"

#include "base.h"
#include "bridge.h"
#include "options.h"
#include "poolshow.h"
#include "ready.h"
#include "switches.h"

#include <cmath>
#include <cstdio>

namespace vr8::bbutton {

namespace {
bool g_managing = false, g_silent = false, g_wait_up = false, g_was = false, g_tapped = false, g_held = false, g_hold_told = false;
float g_down_at = 0.0f, g_pulse_until = -1.0f, g_flick_at = -100.0f;
unsigned g_taps = 0, g_holds = 0;
int g_mode = 0;   // what S_GAME_B says now

bool in_play() {
    return bridge::live() && bridge::flag(bridge::S_ACTIVE) && !bridge::flag(bridge::S_CUTSCENE) && bridge::flag(bridge::S_CAN_USE_HANDS)
        && ready::now().transform != nullptr && !ready::now().screen_open;   // DC-005: a B tap in the case dropped the magazine behind it
}
} // namespace

// 2026-12-31: how often each button was SEEN going down, for the robot: on a busy PC a 0.15 s press can fall between two pictures, and a
// check then blames the mod for a press nobody had (puppet.py tap looks here and presses again)
namespace { struct Seen { const char* name; int slot; bool was; unsigned count; };
Seen g_seen[] = {{"lg", bridge::S_L_GRIP, false, 0}, {"rg", bridge::S_R_GRIP, false, 0}, {"lt", bridge::S_L_TRIGGER, false, 0},
                 {"rt", bridge::S_R_TRIGGER, false, 0}, {"b", bridge::S_R_B, false, 0}};
}
static void count_presses() {
    for (Seen& s : g_seen) {
        const bool down = bridge::flag((bridge::Slot)s.slot);
        if (down && !s.was) ++s.count;
        s.was = down;
    }
}

void frame() {
    count_presses();
    const float now = now_s();
    g_tapped = false;
    const bool manage = !switches::off("bbutton") && in_play();
    g_silent = !switches::off("bbutton") && bridge::live() && (options::has_buttons() || ready::now().screen_open);
    if (manage != g_managing) {
        g_managing = manage;
        LOGI("%s bbutton: %s", TAG, manage ? "B is managed: a tap on letting go, the hold at 0.25 s, the game sees a tap as a pulse" : "B is handed to the game as the controller has it");
        g_was = false; g_held = false; g_pulse_until = -1.0f;
        g_wait_up = manage && bridge::flag(bridge::S_R_B);   // B was already down as play came back (it shut something): that press is nobody's
    }
    if (!manage) { g_mode = 0; bridge::write(bridge::S_GAME_B, 0.0f); return; }
    if (options::has_buttons()) {   // RE8-234: B shuts that screen. Still MANAGED, only silent: the readers take the raw button when nobody manages it (seen: the magazine dropped)
        g_was = false; g_held = false; g_pulse_until = -1.0f; g_mode = 1;
        bridge::write(bridge::S_GAME_B, 1.0f);
        return;
    }
    if (g_wait_up && !bridge::flag(bridge::S_R_B)) g_wait_up = false;
    const bool b = bridge::flag(bridge::S_R_B) && !g_wait_up;
    if (b && !g_was) { g_down_at = now; g_hold_told = false; }
    g_held = b && now - g_down_at >= HOLD_S;
    if (g_held && !g_hold_told) { g_hold_told = true; ++g_holds; LOGI("%s bbutton: B held (hold %u)", TAG, g_holds); }
    if (!b && g_was && now - g_down_at < HOLD_S) {
        g_tapped = true;
        g_pulse_until = now + GAME_PULSE_S;
        ++g_taps;
        LOGI("%s bbutton: B tapped (%.0f ms, tap %u)", TAG, (now - g_down_at) * 1000.0f, g_taps);
    }
    g_was = b;
    g_mode = now < g_pulse_until ? 2 : 1;
    bridge::write(bridge::S_GAME_B, (float)g_mode);
}

bool managing() { return g_managing || g_silent; }
bool tapped() { return g_tapped; }
bool held() { return g_held; }
float held_s() { return g_managing && g_was ? now_s() - g_down_at : 0.0f; }
void flick() { g_flick_at = now_s(); }

float thumb_deg() {
    float set[2] = {FLICK_DEG, FLICK_S};          // tablets.txt: "flick <degrees> <seconds>" (Tefa tunes the look)
    poolshow::numbers("flick", set, 2);
    const float t = set[1] > 0.01f ? (now_s() - g_flick_at) / set[1] : 2.0f;
    if (t < 0.0f || t > 1.0f) return 0.0f;
    return set[0] * std::sin(t * 3.14159265f);
}

std::string state_json() {
    char t[160];
    std::snprintf(t, sizeof t, ",\"bbutton\":{\"managing\":%s,\"held\":%s,\"held_s\":%.2f,\"taps\":%u,\"holds\":%u,\"game\":%d,\"flick\":%.1f}",
                  g_managing ? "true" : "false", g_held ? "true" : "false", held_s(), g_taps, g_holds, g_mode, thumb_deg());
    std::string out = t;
    for (const Seen& s : g_seen) {
        std::snprintf(t, sizeof t, "%s\"%s\":%u", &s == g_seen ? ",\"seen\":{" : ",", s.name, s.count);
        out += t;
    }
    return out + "}";
}

} // namespace vr8::bbutton
