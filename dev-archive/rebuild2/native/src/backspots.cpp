// backspots.cpp -- see backspots.h
#include "backspots.h"

#include "breech.h"
#include "bridge.h"
#include "gate.h"
#include "heal.h"
#include "leftgrip.h"
#include "padpress.h"
#include "pool.h"
#include "puppet.h"
#include "ready.h"
#include "reload.h"
#include "shells.h"
#include "switches.h"

#include <cmath>
#include <cstdio>

namespace vr8::backspots {

namespace {
constexpr float SCREEN_WAIT_S = 1.5f;      // the journal's screen should be up this long after the press, or the log says it is not
float g_cm[SPOTS][4] = {};
float g_read_at = -1000.0f;
int g_right = -1;                          // the right hand's spot of these (holsters.cpp says so)
bool g_left_in = false;                    // the left hand is in the left back spot
bool g_rg_was = false, g_lg_was = false;
float g_journal_at = -1.0f;                // the journal was asked for then and no screen is up yet
unsigned g_drinks = 0, g_journals = 0;

void read_file() {
    if (now_s() - g_read_at < holsters::FILE_EVERY_S) return;
    g_read_at = now_s();
    if (!holsters::read_places(FILE_NAME, TABLE, SPOTS, g_cm)) return;
    for (int i = 0; i < SPOTS; ++i)
        LOGI("%s backspots: %s: %.0f cm right, %.0f up, %.0f forward of the head, %.0f cm big", TAG, TABLE[i].key, g_cm[i][0], g_cm[i][1], g_cm[i][2], g_cm[i][3]);
}

void open_journal(const char* hand) {
    ++g_journals;
    LOGI("%s backspots: %s in the left back spot: the game's map / journal screen asked for", TAG, hand);
    gate::ask(gate::Kind::Button, []() { padpress::press(padpress::Button::MAP); });
    g_journal_at = now_s();
}

// did it come: said once a press, so the first run needs no eyes
void check_journal() {
    if (g_journal_at < 0.0f) return;
    const float t = now_s() - g_journal_at;
    if (ready::now().screen_open) LOGI("%s backspots: a screen of the game is up %.2f s after the press", TAG, t);
    else if (t >= SCREEN_WAIT_S) LOGW("%s backspots: no screen of the game came within %.1f s of the press", TAG, SCREEN_WAIT_S);
    else return;
    g_journal_at = -1.0f;
}

bool left_hand_in(bool closed) {
    const Vec3 hand{bridge::read_at(bridge::S_LEFT_AT, 0), bridge::read_at(bridge::S_LEFT_AT, 1), bridge::read_at(bridge::S_LEFT_AT, 2)};
    if (closed || puppet::on() || bridge::flag(bridge::S_LEFT_ASLEEP) || !std::isfinite(hand.x)) return false;
    if (reload::in_pouch() || shells::in_pouch() || breech::in_pouch()) return false;   // the pouch has the hand
    Vec3 at{};
    float r = 0.0f;
    return place(LEFT_BACK, at, r) && length(hand - at) < r * (g_left_in ? holsters::LEAVE_K : 1.0f);
}
} // namespace

bool place(int i, Vec3& room, float& radius_m) {
    if (i < 0 || i >= SPOTS || switches::off("backspots")) return false;
    read_file();                               // (holsters.cpp asks before this part's own frame())
    radius_m = g_cm[i][3] * 0.01f;
    return holsters::body_spot(g_cm[i][0] * 0.01f, g_cm[i][1] * 0.01f, g_cm[i][2] * 0.01f, room);
}

void right_hand(int i) { g_right = i; }

void frame() {
    check_journal();
    const bool off = switches::off("backspots"), closed = off || !bridge::live() || bridge::flag(bridge::S_CUTSCENE) || ready::now().screen_open;
    if (off) g_right = -1;
    const bool rg = bridge::flag(bridge::S_R_GRIP), lg = bridge::flag(bridge::S_L_GRIP);
    const bool left_was = g_left_in;
    g_left_in = left_hand_in(closed);
    if (g_left_in != left_was) {
        static int told = 0;
        if (told++ < 60) LOGI("%s backspots: the left hand %s the left back spot", TAG, g_left_in ? "is in" : "left");
    }
    if (rg && !g_rg_was && g_right == RIGHT_BACK) {
        ++g_drinks;
        heal::ask("RG in the right back spot");
    } else if (rg && !g_rg_was && g_right == LEFT_BACK) {
        bridge::pulse(1, 0.6f);
        open_journal("RG");
    } else if (lg && !g_lg_was && g_left_in) {
        bridge::pulse(0, 0.6f);
        open_journal("LG");
    }
    g_rg_was = rg;
    g_lg_was = lg;
}

void pose() {
    if (switches::off("backspots") || switches::off("holsters")) return;
    for (int i = 0; i < SPOTS; ++i) {
        if (!leftgrip::sphere_wanted(TABLE[i].key)) continue;
        Vec3 room{}, world{};
        float r = 0.0f;
        if (place(i, room, r) && leftgrip::room_to_world(room, world)) pool::ball(pool::BACKSPOT_FIRST + i, world, r, pool::Colour::HOLSTER);
    }
}

std::string state_json() {
    char t[160];
    std::snprintf(t, sizeof t, ",\"backspots\":{\"right_hand\":\"%s\",\"left_hand\":\"%s\",\"drinks\":%u,\"journals\":%u}", g_right >= 0 ? TABLE[g_right].key : "",
                  g_left_in ? TABLE[LEFT_BACK].key : "", g_drinks, g_journals);
    return t + heal::state_json();
}

} // namespace vr8::backspots
