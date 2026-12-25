// tablets.cpp -- see tablets.h
#include "tablets.h"

#include "base.h"
#include "bbutton.h"
#include "boltright.h"
#include "bridge.h"
#include "cardnums.h"
#include "gateload.h"
#include "holsters.h"
#include "leftgrip.h"
#include "poolshow.h"
#include "ready.h"
#include "switches.h"
#include "tabletmath.h"
#include "things.h"

#include <algorithm>
#include <cmath>
#include <cstdio>

namespace vr8::tablets {

namespace {
constexpr float DEG = 3.14159265f / 180.0f;
constexpr float SLOTS_EVERY_S = 1.0f;      // T3: the slots looked at this often while closed, so their cards are made ahead of the hold
using tabletmath::GUNS;
using tabletmath::MOST;
using things::Thing;
constexpr Thing THING[MOST - GUNS] = {Thing::PIPEBOMB, Thing::MINE, Thing::KNIFE, Thing::MED};   // cards 4..7, tabletmath.h's order

bool g_open = false, g_have_anchor = false;
Vec3 g_anchor{}, g_right{1, 0, 0}, g_toward{0, 0, 1};   // room space: the middle, the player's right, towards the head (flat)
int g_opens = 0, g_placed = 0;
// T4: the pick
tabletmath::Pick g_pick;
Vec3 g_hand0{};                            // the right controller when the hold began (room space)
uint32_t g_weapon[MOST] = {};              // what each card stands for as the hold began, by its number, 0 = an empty quick slot
bool g_have[MOST] = {};                    // ... and whether it can be taken (a thing's card stands there without it too)
float g_lift[MOST] = {}, g_pose_at = -1.0f;   // 0..1: how far each tablet has come towards the player
tabletmath::Layout g_layout = tabletmath::Layout::RING;   // of this opening
tabletmath::Place g_place[MOST] = {};      // each card's middle from the middle of all, cm
float g_slots_at = -1000.0f;
int g_taken = -1, g_takes = 0;             // the last one taken (for the state file)

Vec3 scaled(Vec3 v, float k) { return {v.x * k, v.y * k, v.z * k}; }
Vec3 cross(Vec3 a, Vec3 b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
Vec3 unit(Vec3 v) { const float n = length(v); return n > 1e-6f ? scaled(v, 1.0f / n) : Vec3{0, 0, 1}; }
Quat qmul(Quat a, Quat b) {
    return {a.w * b.x + a.x * b.w + a.y * b.z - a.z * b.y, a.w * b.y - a.x * b.z + a.y * b.w + a.z * b.x,
            a.w * b.z + a.x * b.y - a.y * b.x + a.z * b.w, a.w * b.w - a.x * b.x - a.y * b.y - a.z * b.z};
}
// the turn whose x, y and z axes are the three unit vectors (a right-handed set)
Quat from_axes(Vec3 x, Vec3 y, Vec3 z) {
    const float t = x.x + y.y + z.z;
    Quat q{};
    if (t > 0.0f) { const float s = std::sqrt(t + 1.0f) * 2.0f; q = {(y.z - z.y) / s, (z.x - x.z) / s, (x.y - y.x) / s, 0.25f * s}; }
    else if (x.x > y.y && x.x > z.z) { const float s = std::sqrt(1.0f + x.x - y.y - z.z) * 2.0f; q = {0.25f * s, (y.x + x.y) / s, (z.x + x.z) / s, (y.z - z.y) / s}; }
    else if (y.y > z.z) { const float s = std::sqrt(1.0f + y.y - x.x - z.z) * 2.0f; q = {(y.x + x.y) / s, 0.25f * s, (z.y + y.z) / s, (z.x - x.z) / s}; }
    else { const float s = std::sqrt(1.0f + z.z - x.x - y.y) * 2.0f; q = {(z.x + x.z) / s, (z.y + y.z) / s, 0.25f * s, (x.y - y.x) / s}; }
    const float n = std::sqrt(q.x * q.x + q.y * q.y + q.z * q.z + q.w * q.w);
    return n > 1e-6f ? Quat{q.x / n, q.y / n, q.z / n, q.w / n} : Quat{0, 0, 0, 1};
}
Quat about(Vec3 axis, float deg) { const float h = deg * DEG * 0.5f; return {axis.x * std::sin(h), axis.y * std::sin(h), axis.z * std::sin(h), std::cos(h)}; }

bool test_show() { float v = 0.0f; return poolshow::numbers("show", &v, 1) == 1 && v > 0.5f; }

Vec3 hand_now() { return {bridge::read_at(bridge::S_RIGHT_AT, 0), bridge::read_at(bridge::S_RIGHT_AT, 1), bridge::read_at(bridge::S_RIGHT_AT, 2)}; }

// the piece card i is drawn with, -1 = the plain tablet: a quick slot's weapon has its own card; a thing has a piece of its own, because the
// same knife may lie in a quick slot too and one piece stands in one place only
int piece_of(int i) { return i < GUNS ? poolshow::card(g_weapon[i]) : poolshow::more(i - GUNS, g_weapon[i]); }

const char* key_of(int i) { return i < GUNS ? holsters::TABLE[i].key : things::name(THING[i - GUNS]); }

// which layout, and where its cards stand
void take_layout() {
    const std::string& word = poolshow::setting("layout");
    g_layout = switches::off("cards8") || word == "four" ? tabletmath::Layout::FOUR : word == "rows" ? tabletmath::Layout::ROWS : tabletmath::Layout::RING;
    float gap[2] = {GAP_CM, 0.0f};
    if (g_layout == tabletmath::Layout::FOUR) {
        poolshow::numbers("gap", gap, 1);
        gap[1] = gap[0] * GAP_UP_K;
    } else {
        gap[0] = GAP8_CM[0]; gap[1] = GAP8_CM[1];
        poolshow::numbers("gap8", gap, 2);
    }
    const tabletmath::Place* at = tabletmath::places(g_layout);
    for (int i = 0; i < tabletmath::cards(g_layout); ++i) g_place[i] = {at[i].across * gap[0], at[i].up * gap[1]};
}

// what the cards stand for now (reads of the case)
void look() {
    for (int s = 0; s < GUNS; ++s) { g_weapon[s] = holsters::slot_weapon(s); g_have[s] = g_weapon[s] != 0; }
    for (int i = GUNS; i < MOST; ++i) {
        uint32_t id = 0;
        g_have[i] = tabletmath::cards(g_layout) == MOST && things::in_case(THING[i - GUNS], &id) != nullptr;
        g_weapon[i] = id != 0 && poolshow::card(id) >= 0 ? id : things::first_item(THING[i - GUNS]);   // (a copy with no picture of its own shows the first one's)
    }
}

// the lit tablet follows the hand; a tick on every change
void pick_step() {
    const Vec3 went = hand_now() - g_hand0;
    const bool asleep = bridge::flag(bridge::S_RIGHT_ASLEEP);
    bool can[MOST];
    for (int s = 0; s < MOST; ++s) can[s] = g_have[s] && !asleep;
    const float across = went.x * g_right.x + went.y * g_right.y + went.z * g_right.z;
    if (g_pick.step(across * 100.0f, went.y * 100.0f, g_place, tabletmath::cards(g_layout), can) && g_pick.lit >= 0) bridge::pulse(1, 0.3f);
}

// the hand's and the head's place now -> where the four stand (room space)
bool take_anchor() {
    const Vec3 hand = hand_now();
    const Vec3 head{bridge::read_at(bridge::S_HMD_AT, 0), bridge::read_at(bridge::S_HMD_AT, 1), bridge::read_at(bridge::S_HMD_AT, 2)};
    if (!std::isfinite(hand.x) || !std::isfinite(head.x) || bridge::flag(bridge::S_RIGHT_ASLEEP)) return false;
    Vec3 away = hand - head;
    away.y = 0.0f;
    if (length(away) < 0.05f) return false;          // the hand under the chin: no direction to stand them in
    away = unit(away);
    g_toward = scaled(away, -1.0f);
    g_right = unit(cross(Vec3{0, 1, 0}, g_toward));   // the tablets' own right as the player sees them comes out below by a look
    g_anchor = hand + scaled(away, PUSH_M);
    g_hand0 = hand;
    return true;
}

// a room point and the room's axes there, in the world (the room may be turned and moved against the world)
bool to_world(const Vec3& room, const Vec3& right, const Vec3& toward, Vec3& at, Quat& turn) {
    Vec3 wx{}, wy{}, wz{};
    if (!leftgrip::room_to_world(room, at) || !leftgrip::room_to_world(room + right, wx) ||
        !leftgrip::room_to_world(room + Vec3{0, 1, 0}, wy) || !leftgrip::room_to_world(room + toward, wz)) return false;
    turn = from_axes(unit(wx - at), unit(wy - at), unit(wz - at));
    return std::isfinite(turn.w);
}
} // namespace

bool open() { return g_open; }

void frame() {
    if (switches::off("tablets")) { g_open = false; return; }
    const auto& player = ready::now();
    const bool in_play = player.hands_are_players && bridge::live();
    if (in_play) {      // made ahead of the first hold
        poolshow::want_panels(0, poolshow::PANELS);
        if (!g_open && now_s() - g_slots_at >= SLOTS_EVERY_S) { g_slots_at = now_s(); take_layout(); look(); }
        for (int i = 0; i < tabletmath::cards(g_layout); ++i)
            if (const int p = piece_of(i); p >= 0) poolshow::want_panels(p, 1);
    }
    const bool showing = test_show();
    // not while a hand is off the gun for its reload: the gun hangs on the other hand then
    const bool busy = gateload::active() || boltright::active();
    const bool want = in_play && !player.screen_open && ((bbutton::held() && (g_open || !busy)) || showing);
    if (want && !g_open) {
        g_have_anchor = take_anchor();
        if (g_have_anchor) {
            ++g_opens;
            bridge::pulse(1, 0.3f);
            g_pick = {};
            take_layout();
            look();
            std::fill(g_lift, g_lift + MOST, 0.0f);
            std::string all;
            for (int i = 0; i < tabletmath::cards(g_layout); ++i) all += std::string(i ? ", " : "") + key_of(i) + (g_have[i] ? " " + std::to_string(g_weapon[i]) : " -");
            LOGI("%s tablets: opened (%d): at %.2f %.2f %.2f in the room; %s", TAG, g_opens, g_anchor.x, g_anchor.y, g_anchor.z, all.c_str());
        }
    }
    if (want && g_open && !showing) pick_step();
    if (!want && g_open) {
        // B let go takes the lit one; closed by a film, a screen or a load: nothing is taken
        const bool let_go = in_play && !player.screen_open && bbutton::managing() && !bbutton::held();
        const int s = let_go ? g_pick.lit : -1;
        LOGI("%s tablets: closed, %s", TAG, s >= 0 ? key_of(s) : let_go ? "nothing lit: nothing taken" : "not by B: nothing taken");
        if (s >= 0) {
            ++g_takes; g_taken = s;
            bridge::pulse(1, 0.8f);
            if (s < GUNS) holsters::take(s); else holsters::take_thing(THING[s - GUNS]);
        }
        g_pick = {};
    }
    g_open = want && g_have_anchor;
    if (!want) g_have_anchor = false;
    if (in_play) {                                 // the ammo on the cards, live (cardnums.h): made ahead, read while they are open
        cardnums::Card on_card[MOST];
        for (int i = 0; i < MOST; ++i) on_card[i] = {g_weapon[i], i < GUNS ? cardnums::Kind::BY_ITEM : THING[i - GUNS] == Thing::KNIFE ? cardnums::Kind::NONE : cardnums::Kind::COUNT};
        cardnums::frame(on_card, tabletmath::cards(g_layout), g_open);
    }
}

void pose() {
    g_placed = 0;
    if (!g_open) return;
    float size[3] = {1, 1, 1}, back[3] = {1, 1, 1}, turn_deg[3] = {0, 0, 0};
    float centre[3] = {0, 0, 0}, back_centre[3] = {0, 0, 0};   // the point of the model (its own metres) that stands on the piece's place
    poolshow::numbers("centre", centre, 3);
    poolshow::numbers("backcentre", back_centre, 3);
    poolshow::numbers("size", size, 3);
    poolshow::numbers("backsize", back, 3);
    poolshow::numbers("turn", turn_deg, 3);
    float back_turn_deg[3] = {0, 0, 0};
    poolshow::numbers("backturn", back_turn_deg, 3);
    const int n = tabletmath::cards(g_layout);
    if (n > GUNS) {
        float k = SIZE8_K, far_x = 0.0f, far_y = 0.0f;
        poolshow::numbers("size8", &k, 1);
        for (float& v : size) v *= k;
        for (int i = 0; i < n; ++i) { far_x = std::max(far_x, g_place[i].across * 0.01f); far_y = std::max(far_y, g_place[i].up * 0.01f); }
        back[0] = 2.0f * (far_x + BACK8_EDGE_M) + size[0];
        back[1] = 2.0f * (far_y + BACK8_EDGE_M) + size[1];
        poolshow::numbers("backsize8", back, 3);
    }
    Vec3 at{};
    Quat face{};
    if (!to_world(g_anchor, g_right, g_toward, at, face)) return;
    // the model's own turn, about the tablet's axes: y, then x, then z
    const Quat own = qmul(qmul(about({0, 1, 0}, turn_deg[1]), about({1, 0, 0}, turn_deg[0])), about({0, 0, 1}, turn_deg[2]));
    const Quat turn = qmul(face, own);
    const Quat back_turn = qmul(face, qmul(qmul(about({0, 1, 0}, back_turn_deg[1]), about({1, 0, 0}, back_turn_deg[0])), about({0, 0, 1}, back_turn_deg[2])));
    const Vec3 wr = rotate(face, {1, 0, 0}), wu = rotate(face, {0, 1, 0}), wt = rotate(face, {0, 0, 1});
    const float now = now_s(), step = std::clamp((now - g_pose_at) / LIFT_S, 0.0f, 1.0f);
    g_pose_at = now;
    for (int s = 0; s < n; ++s) {
        g_lift[s] = s == g_pick.lit ? std::min(1.0f, g_lift[s] + step) : std::max(0.0f, g_lift[s] - step);
        const float k = (!g_have[s] && !test_show() ? EMPTY_K : 1.0f) + LIT_GROW * g_lift[s];   // nothing to take there: a smaller tablet
        const Vec3 sz{size[0] * k, size[1] * k, size[2] * k};
        const Vec3 p = at + scaled(wr, g_place[s].across * 0.01f) + scaled(wu, g_place[s].up * 0.01f) + scaled(wt, LIT_M * g_lift[s])
                     - rotate(turn, Vec3{centre[0] * sz.x, centre[1] * sz.y, centre[2] * sz.z});
        const int piece = piece_of(s);
        const bool ready = piece >= 0 && poolshow::panel_ready(piece);
        if (!ready && s >= GUNS) continue;             // still in the making: nothing there for a moment
        poolshow::panel(ready ? piece : poolshow::TABLET_FIRST + s, p, turn, sz);
        if (ready && poolshow::card(g_weapon[s]) >= 0) cardnums::show(s, p, turn, sz, wt);   // (a plain tablet has no patch for them)
        ++g_placed;
    }
    poolshow::panel(poolshow::BACKDROP, at + scaled(wt, -BACK_M) - rotate(back_turn, Vec3{back_centre[0] * back[0], back_centre[1] * back[1], back_centre[2] * back[2]}),
                    back_turn, {back[0], back[1], back[2]});
}

std::string state_json() {
    char t[320];
    std::snprintf(t, sizeof t, ",\"tablets\":{\"open\":%s,\"opens\":%d,\"placed\":%d,\"at\":[%.3f,%.3f,%.3f],\"lit\":%d,\"taken\":%d,\"takes\":%d,\"layout\":\"%s\",\"weapons\":[",
                  g_open ? "true" : "false", g_opens, g_placed, g_anchor.x, g_anchor.y, g_anchor.z, g_pick.lit, g_taken, g_takes,
                  g_layout == tabletmath::Layout::FOUR ? "four" : g_layout == tabletmath::Layout::ROWS ? "rows" : "ring");
    std::string out = t;
    for (int i = 0; i < tabletmath::cards(g_layout); ++i) out += (i ? "," : "") + std::to_string(g_have[i] ? g_weapon[i] : 0u);
    return out + "]}" + cardnums::state_json();
}

} // namespace vr8::tablets
