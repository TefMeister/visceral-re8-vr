// heal.cpp -- see heal.h
#include "heal.h"

#include "base.h"
#include "bridge.h"
#include "gate.h"
#include "gunpick.h"
#include "padpress.h"
#include "switches.h"
#include "things.h"

#include <cstdio>

namespace vr8::heal {

namespace {
int g_before = -1;                         // how many the case held when the button was pressed
float g_look_at = -1.0f;                   // when to look again, -1 = nothing asked
unsigned g_asked = 0, g_drunk = 0, g_refused = 0;

int yes_no(MO* o, const char* method) {    // 1 / 0, -1 = could not be asked
    uint8_t v = 0;
    return o != nullptr && gunpick::call(o, method, {}, nullptr, &v, sizeof v) ? (v != 0 ? 1 : 0) : -1;
}

void refuse(const std::string& who, const char* why) {
    ++g_refused;
    bridge::pulse(1, 0.2f);
    LOGI("%s heal: %s: %s: nothing drunk", TAG, who.c_str(), why);
}

void make(const std::string& who) {
    const int have = things::count(things::Thing::MED);
    MO* status = gunpick::player_status();
    const int full = yes_no(status, "get_isMaxHealth"), takes = yes_no(status, "get_isQuickUseItemCommandAcceptable");
    if (have == 0) { refuse(who, "no med drink in the case"); return; }
    if (full == 1) { refuse(who, "the health is full"); return; }
    if (takes == 0) { refuse(who, "the game takes no quick use now"); return; }
    // -1 = could not be asked: the button is pressed all the same, the game asks itself
    ++g_asked;
    bridge::pulse(1, 0.6f);
    LOGI("%s heal: %s: %d in the case, full health %d, the game takes it %d (-1 = could not ask)", TAG, who.c_str(), have, full, takes);
    padpress::press(padpress::Button::HEAL);
    g_before = have;
    g_look_at = now_s() + DONE_S;
}
} // namespace

void ask(const char* who) {
    if (switches::off("heal")) return;
    gate::ask(gate::Kind::Button, [name = std::string(who)]() { make(name); });
}

void frame() {
    if (g_look_at < 0.0f || now_s() < g_look_at) return;
    g_look_at = -1.0f;
    const int now = things::count(things::Thing::MED);
    if (now >= 0 && now < g_before) { ++g_drunk; LOGI("%s heal: drunk: %d in the case before, %d now", TAG, g_before, now); }
    else LOGW("%s heal: the button was pressed and the case still holds %d (it held %d)", TAG, now, g_before);
}

std::string state_json() {
    char t[96];
    std::snprintf(t, sizeof t, ",\"heal\":{\"asked\":%u,\"drunk\":%u,\"refused\":%u}", g_asked, g_drunk, g_refused);
    return t;
}

} // namespace vr8::heal
