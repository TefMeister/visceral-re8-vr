// backspots.cpp -- see backspots.h
#include "backspots.h"

#include "breech.h"
#include "bridge.h"
#include "handed.h"
#include "heal.h"
#include "journal.h"
#include "leftgrip.h"
#include "medhand.h"
#include "pool.h"
#include "puppet.h"
#include "ready.h"
#include "reload.h"
#include "sides.h"
#include "shells.h"
#include "spare.h"
#include "sparefire.h"
#include "switches.h"

#include <cmath>
#include <cstdio>

namespace vr8::backspots {

namespace {
float g_cm[SPOTS][4] = {};
float g_read_at = -1000.0f;
int g_right = -1;                          // the right hand's spot of these (holsters.cpp says so)
bool g_left_in = false;                    // the left hand is in the left back spot
bool g_rg_was = false, g_lg_was = false;
unsigned g_drinks = 0;

void read_file() {
    if (now_s() - g_read_at < holsters::FILE_EVERY_S) return;
    g_read_at = now_s();
    if (!holsters::read_places(FILE_NAME, TABLE, SPOTS, g_cm)) return;
    for (int i = 0; i < SPOTS; ++i)
        LOGI("%s backspots: %s: %.0f cm right, %.0f up, %.0f forward of the head, %.0f cm big", TAG, TABLE[i].key, g_cm[i][0], g_cm[i][1], g_cm[i][2], g_cm[i][3]);
}

bool left_hand_in(bool closed) {
    const Vec3 hand{bridge::read_at(bridge::S_LEFT_AT, 0), bridge::read_at(bridge::S_LEFT_AT, 1), bridge::read_at(bridge::S_LEFT_AT, 2)};
    if (closed || sides::left_handed() || puppet::on() || bridge::flag(bridge::S_LEFT_ASLEEP) || !std::isfinite(hand.x)) return false;
    if (!spare::now().out && (reload::in_pouch() || shells::in_pouch() || breech::in_pouch())) return false;   // the pouch has the hand (not with the spare in it)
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
void right_hand_alone(bool closed) {
    const Vec3 hand{bridge::read_at(bridge::S_RIGHT_AT, 0), bridge::read_at(bridge::S_RIGHT_AT, 1), bridge::read_at(bridge::S_RIGHT_AT, 2)};
    Vec3 at{};
    float r = 0.0f;
    const bool in = !closed && !bridge::flag(bridge::S_RIGHT_ASLEEP) && std::isfinite(hand.x) && place(RIGHT_BACK, at, r) && length(hand - at) < r * (g_right == RIGHT_BACK ? holsters::LEAVE_K : 1.0f);
    g_right = in ? (int)RIGHT_BACK : -1;
}

void frame() {
    journal::frame();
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
        medhand::ask("RG in the right back spot");   // 2026-12-29 (F-728): into the hand; RT drinks it
    } else if (lg && !g_lg_was && g_left_in) {
        bridge::pulse(0, 0.6f);
        spare::press("LG in the left back spot");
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
    std::snprintf(t, sizeof t, ",\"backspots\":{\"right_hand\":\"%s\",\"left_hand\":\"%s\",\"drinks\":%u}", g_right >= 0 ? TABLE[g_right].key : "",
                  g_left_in ? TABLE[LEFT_BACK].key : "", g_drinks);
    return t + heal::state_json() + medhand::state_json() + journal::state_json() + spare::state_json() + handed::state_json() + sparefire::state_json();
}

} // namespace vr8::backspots
