// breech.cpp -- see breech.h
#include "breech.h"

#include "ammo.h"
#include "bbutton.h"
#include "breechmath.h"
#include "breechset.h"
#include "bridge.h"
#include "gate.h"
#include "gateload.h"
#include "gun.h"
#include "gunrounds.h"
#include "gunsounds.h"
#include "jointwriter.h"
#include "pool.h"
#include "poolshow.h"
#include "puppet.h"
#include "ready.h"
#include "reload.h"
#include "spare.h"
#include "switches.h"

#include <algorithm>
#include <cstdio>
#include <map>

namespace vr8::breech {

using namespace posemath;
using namespace breechmath;
using breechset::v;
using leftgrip::Part;

namespace {
// ---- the named numbers (the ones a look is tuned with are in breechset.h) -------------------------------------------
constexpr float CASES_FALL_DEG = 30.0f;      // the muzzle this far up with the drum open: the cases fall out
constexpr float CASE_PUSH_MS = 0.4f;         // ... out of the chambers' backs this fast
constexpr float PULL_M = 0.10f;              // a case is out of the chamber, a grenade starts on its way in, this far behind its seat
constexpr float WELL_R_M = 0.07f;            // the chamber end's zone when zones.json names none
constexpr float LEAVE_K = 1.5f;              // a grenade just taken out goes in again only after the hand was this many sizes away
constexpr float IN_HAND_M = 0.05f, IN_HAND_SWAP_M = 0.08f;   // the hand follows it in no nearer than this to its seat; ... with a case in the palm
constexpr float TAKE_S = 0.10f;              // the hand onto a case; a case from the palm into the fingers
constexpr float FALL_S = 0.6f, FALL_G = 9.8f, FALL_SPIN_DEG_S = 540.0f;   // a case thrown away (gunrounds.cpp's numbers)
constexpr uint32_t FLASH_ROUND = 1583016682; // the GM 79's flash grenade; any other = the explosive one [measured 2026-11-25]
constexpr float RETURN_S = 0.15f;            // the hand back to the controller
constexpr float TURN_FOLLOW = 0.6f;          // the flick's turn rate is smoothed by this much a frame
constexpr float POUCH_LEAVE_K = 1.2f;
constexpr float HC_ROUND_R = 0.006f, HC_ROUND_LEN = 0.040f, GM_ROUND_R = 0.020f, GM_ROUND_LEN = 0.090f;   // for the fingers to close on
constexpr int MAX_LINES = 300;

const char* const HELD_NAME[] = {"empty", "live", "case", "in", "out"};

// ---- the gun in hand --------------------------------------------------------------------------------------------
struct Joint { MO* j = nullptr; Pose rest{}; bool ok = false, wrote = false; };
Joint g_part, g_latch;                       // the drum or the barrel; the latch
MO* g_parent = nullptr;                      // the joint the part hangs on (none: the gun's own transform)
MO* g_end = nullptr;                         // vfx_muzzle2: the barrel's chamber end
unsigned g_gun = ~0u, g_player = ~0u;
bool g_was = false;
std::map<std::string, int> g_emptied;        // per gun id
Drum g_drum;
Barrel g_barrel;
Flick g_flick;
float g_k = 0.0f, g_latch_k = 0.0f;          // drawn: how far the part is open, how far the latch is turned
float g_load_k = 0.0f;                       // the left hand's way to its place behind the drum
Pose g_gun_w{}, g_part_w{}, g_part_rest{};   // the gun in the world; its part there as drawn; at rest in the gun's own frame
bool g_place_ok = false;

// ---- the left hand ----------------------------------------------------------------------------------------------
int g_rounds = 0, g_palm = 0;                // the drum: rounds in the hand; ... of them drawn in the palm
Chamber g_c;                                 // the barrel: the hand's one round or case (breechmath.h)
bool g_lg_was = false, g_b_was = false, g_in_pouch = false, g_asked = false;
bool g_seating = false;                      // the grenade is in, the game's count follows on the next frame
float g_well_d = -1.0f, g_well_r = WELL_R_M;
Vec3 g_well_c{};
Pose g_fingers{}, g_drawn{};                 // where the fingers hold a round; the drum's round there
bool g_fingers_ok = false, g_drawn_ok = false;
Pose g_hand_w{}, g_hand_last{}, g_hand_rel{};   // the hand as drawn; when it last rode; on the round it rides with
Pose g_round_w{}, g_case_w{};                // the grenade and the spent case, as drawn outside the chamber
bool g_round_ok = false, g_case_ok = false, g_riding = false;
Pose g_from_on{}, g_from_hand{};             // where a move began: in the barrel's frame, in the hand's
Vec3 g_snap{};
float g_t0 = -100.0f, g_return_t0 = -100.0f, g_fall_t0 = -1.0f;
Pose g_fall{};
int g_in_was = -99;
uint32_t g_kind = 0;                         // which grenade was last in the barrel: its spent case has that colour
Quat g_turn_was{0, 0, 0, 1};
float g_rate = 0.0f, g_last = -1.0f, g_last_pose = -1.0f;
int g_lines = 0;

template <class... A> void say(const char* fmt, A... a) {
    if (g_lines++ >= MAX_LINES) return;
    char t[300];
    std::snprintf(t, sizeof t, fmt, a...);
    LOGI("%s breech: %s", TAG, t);
}

bool kind_is(gun::Breech b) { const auto& g = gun::now(); return g.transform != nullptr && g.kind != nullptr && g.kind->breech == b; }
bool barrel() { return kind_is(gun::Breech::BREAK); }
bool mine() { return ours() && !gateload::ours(); }   // the Handcannon or the GM 79

Call& tf_position() { static Call c("via.Transform", "get_Position", 0); return c; }
Call& tf_rotation() { static Call c("via.Transform", "get_Rotation", 0); return c; }
Call& j_position() { static Call c("via.Joint", "get_Position", 0); return c; }
Call& j_rotation() { static Call c("via.Joint", "get_Rotation", 0); return c; }
Call& j_parent() { static Call c("via.Joint", "get_Parent", 0); return c; }
Call& j_local_position() { static Call c("via.Joint", "get_LocalPosition", 0); return c; }
bool world_of(MO* j, Pose& out) {
    if (j == nullptr || !j_position().value(j, &out.p, sizeof out.p) || !j_rotation().value(j, &out.q, sizeof out.q)) return false;
    out.q = qnorm(out.q);
    return finite(out);
}
bool local_of(MO* j, Pose& out) {
    if (j == nullptr || !j_local_position().value(j, &out.p, sizeof out.p) || !jointwriter::read_local_rotation(j, out.q)) return false;
    out.q = qnorm(out.q);
    return finite(out);
}
bool gun_world(Pose& out) {
    MO* tf = gun::now().transform;
    if (tf == nullptr || !tf_position().value(tf, &out.p, sizeof out.p) || !tf_rotation().value(tf, &out.q, sizeof out.q)) return false;
    out.q = qnorm(out.q);
    return finite(out);
}

int free_now() { const int cap = ammo::capacity(), in = ammo::loaded(); return cap > 0 && in >= 0 ? std::max(0, cap - in) : 0; }
int cases_in() { return std::max(0, free_now() - emptied()); }

void reset() {
    g_part = g_latch = Joint{};
    g_parent = g_end = nullptr;
    g_drum = Drum{};
    g_barrel = Barrel{};
    g_flick = Flick{};
    g_k = g_latch_k = g_load_k = g_rate = 0.0f;
    g_place_ok = g_fingers_ok = g_drawn_ok = g_round_ok = g_case_ok = g_riding = g_in_pouch = g_asked = g_seating = false;
    g_well_d = -1.0f;
    g_rounds = 0;
    g_c = Chamber{};
    g_t0 = g_return_t0 = -100.0f;
    g_fall_t0 = -1.0f;
    g_in_was = -99;
    g_last = g_last_pose = -1.0f;
}
void look(const gun::Now& g) {
    g_part.j = g.slide;                      // gun.cpp: "Cylinder" or "Carrier"
    g_parent = g_part.j != nullptr ? j_parent().ptr(g_part.j) : nullptr;
    g_part.ok = g_part.wrote = gunrounds::rest_of(g_part.j, g_part.rest);   // wrote: put there once (it may have been put away open)
    if (barrel()) {
        g_latch.j = jointwriter::joint_by_name(g.transform, L"Lever");
        g_latch.ok = g_latch.wrote = gunrounds::rest_of(g_latch.j, g_latch.rest);
        g_end = jointwriter::joint_by_name(g.transform, L"vfx_muzzle2");
    }
    LOGI("%s breech: the %s: its %s %s (rest %.3f %.3f %.3f)%s%s; %d empty chamber(s) known", TAG, g.kind->name, barrel() ? "barrel" : "drum", g_part.ok ? "found" : "NOT FOUND: nothing moves",
         g_part.rest.p.x, g_part.rest.p.y, g_part.rest.p.z, barrel() ? g_latch.ok ? ", the latch found" : ", the latch NOT found" : "", barrel() ? g_end ? ", the chamber end found" : ", the chamber end NOT found" : "", emptied());
}

int case_piece() { return g_kind == FLASH_ROUND ? poolshow::SHELL_FLASH : poolshow::SHELL_EXPLOSIVE; }
// the part's own move now, in the gun's frame (nothing = shut)
Pose move_now() {
    if (barrel()) return hinged(g_part_rest, {1, 0, 0}, v(breechset::BARREL_DEG) * g_k);
    return crane(g_part_rest.p, v(breechset::DRUM_DOWN_CM) * 0.01f, v(breechset::DRUM_DEG) * g_k);
}
Pose chamber(int i) { Pose s{}; gunrounds::seat(i, s); return mul(g_part_w, s); }   // a chamber's round at rest, in the world
Pose pulled_out(float m) { Pose s{}; gunrounds::seat(0, s); s.p.z -= m; return mul(g_part_w, s); }   // the barrel's one, this far out of its back

void load_one() {
    g_asked = true;
    gate::ask(gate::Kind::Reload, []() {
        g_asked = g_seating = false;
        const int empty = emptied();   // before: with the round in, one chamber fewer counts as free already (2026-12-25: the fifth never went in)
        const int n = ammo::load_from_carried(1);
        ammo::tell_display();
        if (n > 0) { set_emptied(empty - 1); if (g_rounds > 0) --g_rounds; }
        bridge::pulse(0, 0.6f);
        bridge::pulse(1, 0.35f);
        if (n > 0) gunsounds::say(gunsounds::Moment::ROUND_IN);   // RE8-226
        say("%s (loaded %d of %d, carried %d, %d left in the hand)", n > 0 ? "a round is in" : "NO round went in", ammo::loaded(), ammo::capacity(), ammo::carried(), g_rounds);
    });
}
void not_out(const char* why) { g_c.held = Held::EMPTY; say("%s", why); }
void take_live_out() {   // the live grenade taken out: back with the carried ones, which is what the hand now holds one of
    g_asked = true;
    gate::ask(gate::Kind::Reload, []() {
        g_asked = false;
        const int had = ammo::loaded();
        if (had <= 0 || !ammo::set_loaded(had - 1)) { not_out("the live round could not be taken out"); return; }
        if (ammo::give_to_carried(ammo::bullet(), 1) < 1) {
            ammo::set_loaded(had);
            not_out("the carried ammo would not take the live round: it stays in the gun");
            return;
        }
        set_emptied(emptied() + 1);
        ammo::tell_display();
        say("the live round is out of the barrel (loaded %d, carried %d)", ammo::loaded(), ammo::carried());
    });
}

bool pouch() {   // is the left hand in the ammo pouch; returns whether it was
    Vec3 spot{};
    float r = 0.0f;
    const bool was = g_in_pouch;
    if (bridge::flag(bridge::S_LEFT_ASLEEP) || !reload::pouch_spot(spot, r)) g_in_pouch = false;
    else {
        const Vec3 left{bridge::read_at(bridge::S_LEFT_AT, 0), bridge::read_at(bridge::S_LEFT_AT, 1), bridge::read_at(bridge::S_LEFT_AT, 2)};
        g_in_pouch = length(left - spot) < (was ? r * POUCH_LEAVE_K : r);
    }
    return was;
}
void drum_pouch(bool lg, bool press, bool was) {
    if (!lg && g_rounds > 0 && !g_asked) { g_rounds = 0; say("LG let go: the rounds go back in the pouch"); }
    if (!(press || (lg && g_in_pouch && !was)) || !g_in_pouch || g_rounds > 0 || leftgrip::docked() != Part::NONE || ready::now().screen_open) return;
    const int n = std::min(emptied(), std::max(0, ammo::carried()));
    if (n <= 0) {
        bridge::pulse(0, 0.2f);
        say("LG at the pouch: nothing taken (%d chamber(s) empty, %d with a spent case, %d carried)", emptied(), cases_in(), ammo::carried());
        return;
    }
    g_rounds = n;
    bridge::pulse(0, 0.5f);
    say("LG at the pouch: %d round(s) in the left hand (%d empty, %d carried)", n, emptied(), ammo::carried());
}

void drum_frame(bool lg, bool lt, float now) {
    DrumIn in;
    in.docked = leftgrip::docked() == Part::SLIDE && !puppet::on();
    in.lt = lt;
    in.in_hand = g_asked ? 0 : g_rounds;
    in.free = emptied();
    Vec3 lp{}, rp{};
    Quat lq{}, rq{};
    const bool both = leftgrip::controller_room(false, lp, lq) && leftgrip::controller_room(true, rp, rq);
    if (both) in.left_m = -rotate(conjugate(rq), lp - rp).x;   // a controller's own +x is its right
    if (g_asked) return;   // a round is on its way in: a press now is seen on the next frame, not taken for "the hand is empty, shut it"
    switch (g_drum.step(in)) {
    case DrumSays::TAKEN: say("LT on the drum: drag it %.0f cm out to the left", DRUM_DRAG_M * 100.0f); break;
    case DrumSays::SLIPPED: say("LT let go before the drum was out: it stays shut"); break;
    case DrumSays::OPENED: gunsounds::say(gunsounds::Moment::OPENS); bridge::pulse(0, 0.8f); bridge::pulse(1, 0.5f); say("the drum is OPEN (loaded %d, %d spent case(s), %d empty)", ammo::loaded(), cases_in(), emptied()); break;
    case DrumSays::LOAD: load_one(); break;
    case DrumSays::SHUT: gunsounds::say(gunsounds::Moment::SHUTS); bridge::pulse(0, 0.8f); bridge::pulse(1, 0.5f); say("LT with no round in the hand: the drum is SHUT (loaded %d)", ammo::loaded()); break;
    case DrumSays::NOTHING: break;
    }
    if (!g_drum.open) return;
    if (!in.docked && both) {   // the gun hand's flick, seen from where the headset faces
        const Quat hq{bridge::read_at(bridge::S_HMD_TURN, 0), bridge::read_at(bridge::S_HMD_TURN, 1), bridge::read_at(bridge::S_HMD_TURN, 2), bridge::read_at(bridge::S_HMD_TURN, 3)};
        Vec3 f = rotate(hq, Vec3{0, 0, -1});
        f.y = 0.0f;
        const float n = length(f);
        if (n > 1e-4f) {
            f = scaled(f, 1.0f / n);
            if (const int way = g_flick.step({dot(rp, {-f.z, 0, f.x}), rp.y, dot(rp, f)}, now)) {
                g_drum.shut();
                bridge::pulse(1, 0.8f);
                gunsounds::say(gunsounds::Moment::SHUTS);
                say("a flick %s: the drum is SHUT (loaded %d)", way == 1 ? "to the right" : "up", ammo::loaded());
            }
        }
    }
    if (g_drum.open && g_place_ok && g_k >= 1.0f && cases_in() > 0 && rotate(g_gun_w.q, {0, 0, 1}).y >= std::sin(CASES_FALL_DEG * 3.14159265f / 180.0f)) {
        const int from = std::max(0, ammo::loaded()), n = cases_in();
        for (int i = from; i < from + n; ++i) gunrounds::drop(i, chamber(i), rotate(g_part_w.q, {0, 0, -CASE_PUSH_MS}));
        set_emptied(free_now());
        bridge::pulse(1, 0.4f);
        gunsounds::say(gunsounds::Moment::CASE_OUT);
        say("muzzle up: %d spent case(s) fall out", n);
    }
    // rounds in the hand brought to the drum with LG still held: the hand docks as if LG had just been pressed
    if (g_rounds > 0 && lg && leftgrip::docked() == Part::NONE && leftgrip::hand_in() == Part::SLIDE) leftgrip::take_now();
}

// what the hand does with the round and the case, once the barrel's own step is done
void chamber_frame(bool lg, bool lt, float now) {
    if (const int in = ammo::loaded(); in != g_in_was) { g_in_was = in; if (in > 0 || g_kind == 0) g_kind = ammo::bullet(); }
    ChamberIn c;
    c.lg = lg;
    c.lt = lt;
    c.at_pouch = g_in_pouch && !ready::now().screen_open;
    c.at_well = g_well_d >= 0.0f && g_well_d < g_well_r;
    c.away = g_well_d > g_well_r * LEAVE_K;
    c.free = leftgrip::docked() == Part::NONE;
    Vec3 top{};
    c.nearest = leftgrip::hand_in() == Part::NONE || !anchor(top) || g_well_d <= length(g_fingers.p - top);
    c.open = g_barrel.open;
    c.spent = cases_in() > 0;
    c.live = ammo::loaded() > 0;
    c.carried = std::max(0, ammo::carried());
    c.busy = g_asked;
    const Held was = g_c.held;
    const unsigned s = g_c.step(c, now);
    if (s & THROWN) {
        if (g_case_ok) { g_fall = g_case_w; g_fall_t0 = now; }
        say("the spent case is thrown away");
    }
    if (s & TO_POUCH) say("LG let go: the grenade goes back in the pouch");
    if (s & NONE_THERE) { bridge::pulse(0, 0.2f); say("LG at the pouch: nothing taken (%s, %d carried)", c.live ? "a live one is in the barrel" : "none left", c.carried); }
    if (s & TOOK_ONE) { g_t0 = -100.0f; bridge::pulse(0, 0.5f); say("LG at the pouch: a grenade in the left hand (%s in the barrel, %d carried)", c.spent ? "a spent case" : "nothing", c.carried); }
    if (s & (GOES_IN | CASE_OUT | LIVE_OUT)) {   // the animation takes over: the hand rides with what it has
        const Pose with = s & GOES_IN ? g_round_w : pulled_out(0.0f);
        g_from_on = mul(inverse(g_part_w), with);
        g_hand_rel = mul(inverse(with), g_hand_w);
        g_snap = s & GOES_IN ? Vec3{} : rotate(conjugate(with.q), g_well_c - g_fingers.p);
        g_riding = finite(g_hand_rel);
        bridge::pulse(0, 0.4f);
    }
    if (s & GOES_IN) say("the grenade is at the chamber (%.1f cm): %s", g_well_d * 100.0f, s & SWAPS ? "the spent case comes out, it goes in" : "it goes in");
    if (s & (SWAPS | CASE_OUT)) set_emptied(emptied() + 1);
    if (s & (SWAPS | CASE_OUT)) gunsounds::say(gunsounds::Moment::CASE_OUT);
    if (s & CASE_OUT) say("LG at the chamber: the spent case comes out into the hand");
    if (s & LIVE_OUT) { say("LG + LT at the chamber: the live round comes out"); take_live_out(); }
    if (s & SEATED) { g_seating = true; load_one(); }
    if ((was == Held::IN || was == Held::OUT) && (g_c.held == Held::CASE || g_c.held == Held::LIVE)) {   // from the palm into the fingers
        g_from_hand = mul(inverse(g_hand_w), g_c.held == Held::CASE ? g_case_w : g_round_w);
        g_t0 = now;
    }
}

void barrel_frame(bool lg, bool lt, bool b, float now, float dt) {
    BarrelIn in;
    in.nudge_m = std::max(0.005f, v(breechset::NUDGE_CM) * 0.01f);
    in.tap = bbutton::managing() ? bbutton::tapped() : b && !g_b_was;
    const Part docked = leftgrip::docked();
    in.both = lt && !puppet::on() && (docked == Part::SLIDE || docked == Part::GRIP);
    Vec3 lp{}, rp{};
    Quat lq{}, rq{};
    if (leftgrip::controller_room(true, rp, rq)) {
        Quat d = qmul(conjugate(g_turn_was), rq);
        if (d.w < 0.0f) d = {-d.x, -d.y, -d.z, -d.w};
        const float s = std::sqrt(d.x * d.x + d.y * d.y + d.z * d.z);
        const float rate = g_last < 0.0f || dt < 0.001f || dt > 0.1f || s < 1e-6f ? 0.0f : d.x / s * 2.0f * std::atan2(s, d.w) / dt * 57.29578f;   // + = the muzzle comes up
        g_rate += (rate - g_rate) * TURN_FOLLOW;
        g_turn_was = rq;
        if (leftgrip::controller_room(false, lp, lq)) in.down_m = rp.y - lp.y;
        else in.both = false;
    } else g_rate = 0.0f;
    in.pitch_rate = g_rate;
    if (g_c.held == Held::IN || g_c.held == Held::OUT) { in.both = false; in.pitch_rate = 0.0f; }   // it does not shut on a round half way
    const unsigned s = g_barrel.step(in, now, dt);
    if (in.tap && !(s & HANGS)) bbutton::flick();
    if (s & HANGS) say("right B: the barrel hangs open: shut it first");
    if (s & LATCHED) { bridge::pulse(0, 0.2f); say("LG + LT on the barrel, but its latch is shut: right B first"); }
    if (s & (LATCH_OPEN | LATCH_SHUT)) { bridge::pulse(1, 0.3f); say("the latch is %s", s & LATCH_OPEN ? "OPEN" : "shut: it fires again"); }
    if (s & GRABBED) say("LG + LT on the barrel's %s (%.0f %% open)", docked == Part::GRIP ? "front grip" : "top", g_barrel.ang0 * 100.0f);
    if (s & NUDGED) say("a nudge %s: the barrel goes the rest by itself", g_barrel.move == Barrel::Move::SHUTTING ? "up" : "down");
    if (s & (FELL | LET_GO)) say(s & FELL ? "a flick down: the barrel falls open" : "the barrel let go part way: it falls open");
    if (s & SWUNG) say("a flick up: the barrel swings shut");
    if (s & OPENED) { gunsounds::say(gunsounds::Moment::OPENS); bridge::pulse(0, 0.6f); bridge::pulse(1, 0.8f); say("the barrel is OPEN (loaded %d, %d case in it)", ammo::loaded(), cases_in()); }
    if (s & SHUT) { gunsounds::say(gunsounds::Moment::SHUTS); bridge::pulse(1, 0.8f); say("the barrel is SHUT (loaded %d)", ammo::loaded()); }

    chamber_frame(lg, lt, now);
}
} // namespace

bool ours() {
    static const bool off = switches::off("breech") || switches::off("reload") || switches::off("leftgrip") || switches::off("partmove");   // it stands on all of these
    const auto& g = gun::now();
    return !off && g.transform != nullptr && g.kind != nullptr && g.kind->breech != gun::Breech::NONE;
}

bool works() { return ours() && (gateload::ours() ? gateload::works() : g_was && g_part.ok); }

int emptied() {
    const auto& g = gun::now();
    if (g.kind == nullptr) return 0;
    const auto it = g_emptied.find(g.kind->id);
    return it == g_emptied.end() ? 0 : std::clamp(it->second, 0, free_now());   // loaded another way: those chambers are not empty now
}
void set_emptied(int n) { if (gun::now().kind != nullptr) g_emptied[gun::now().kind->id] = std::max(0, n); }

void frame() {
    breechset::frame();
    gunrounds::frame();
    const auto& g = gun::now();
    const auto& player = ready::now();
    if (player.generation != g_player) { g_player = player.generation; g_emptied.clear(); reset(); g_gun = ~0u; }   // a load: the old player's cases
    const bool new_gun = g.generation != g_gun;
    if (new_gun) { g_gun = g.generation; reset(); }
    if (!ours()) {
        if (g_was && switches::off("rack")) bridge::write(bridge::S_BLOCK_FIRE, 0.0f);   // (rack.cpp writes it otherwise)
        if (g_was) reset();
        g_was = false;
        return;
    }
    if (const auto it = g_emptied.find(g.kind->id); it != g_emptied.end()) it->second = emptied();   // kept true: a shot makes a case, never an empty chamber
    if (gateload::ours()) { g_was = true; return; }   // the Wolfsbane: gateload.cpp's own frame
    if (new_gun || !g_was) look(g);
    g_was = true;
    const float now = now_s();
    static Step frame_step; const float frame_gap = frame_step.gap();   // RE8-320: the step in whole precision
    const float dt = g_last < 0.0f ? 0.0f : std::clamp(frame_gap, 0.0f, 0.1f);
    const bool here = player.hands_are_players;
    const bool lg = here && leftgrip::grip_held(), lt = here && !spare::beside() && bridge::flag(bridge::S_L_TRIGGER), b = here && bridge::flag(bridge::S_R_B);
    const bool lg_press = lg && !g_lg_was;
    const bool was_in = pouch();
    if (barrel()) barrel_frame(lg, lt, b, now, dt);
    else { drum_pouch(lg, lg_press, was_in); drum_frame(lg, lt, now); }
    g_lg_was = lg;
    g_b_was = b;
    g_last = now;
    bridge::write(bridge::S_BLOCK_FIRE, (barrel() ? g_barrel.blocks_fire() : g_drum.open || g_drum.dragging) ? 1.0f : 0.0f);
}

void pose() {
    g_place_ok = false;
    if (!mine() || !g_part.ok) return;
    const float now = now_s();
    static Step frame_step; const float frame_gap = frame_step.gap();   // RE8-320: the step in whole precision
    const float dt = g_last_pose < 0.0f ? 0.0f : std::clamp(frame_gap, 0.0f, 0.1f);
    g_last_pose = now;
    if (barrel()) g_k = g_barrel.ang;
    else g_k = toward(g_k, g_drum.open ? 1.0f : g_drum.pulled, dt, v(breechset::DRUM_S));
    g_load_k = toward(g_load_k, !barrel() && g_drum.open && g_rounds > 0 ? 1.0f : 0.0f, dt, v(breechset::LOAD_S));
    // shut and not written: the game's own turn of the drum (each shot) is its rest from here
    Pose as_is{}, body{};
    if (g_k <= 0.0f && !g_part.wrote && local_of(g_part.j, as_is)) g_part.rest = as_is;
    if (!gun_world(g_gun_w) || !(g_parent != nullptr ? world_of(g_parent, body) : gun_world(body))) return;
    const Pose to_gun = inverse(g_gun_w);
    g_part_rest = mul(mul(to_gun, body), g_part.rest);
    g_part_w = mul(g_gun_w, mul(move_now(), g_part_rest));
    g_place_ok = finite(g_part_w);
    if (!g_place_ok) return;
    if (g_k > 0.0f || g_part.wrote) {   // one more frame at rest after the way home
        const Pose l = g_k > 0.0f ? mul(inverse(body), g_part_w) : g_part.rest;
        jointwriter::ask_joint_local(jointwriter::Owner::Breech, g_part.j, l.p, l.q);
        g_part.wrote = g_k > 0.0f;
    }
    if (g_latch.ok) {
        g_latch_k = toward(g_latch_k, g_barrel.latch ? 1.0f : 0.0f, dt, v(breechset::LATCH_S));
        if (g_latch_k > 0.0f || g_latch.wrote) {
            jointwriter::ask_joint_local(jointwriter::Owner::Breech, g_latch.j, g_latch.rest.p, qnorm(qmul(g_latch.rest.q, axis_turn({0, 1, 0}, v(breechset::LATCH_DEG) * g_latch_k))));
            g_latch.wrote = g_latch_k > 0.0f;
        }
    }
    if (barrel()) poolshow::want_panels(case_piece(), 1);   // made in the background, ready before the first swap
    if (barrel() && g_end != nullptr) {   // where a grenade goes in: the chamber end as the barrel is drawn, moved by the app's row
        Pose end_on{};
        if (local_of(g_end, end_on)) {
            Vec3 off{};
            g_well_r = WELL_R_M;
            leftgrip::zone_numbers("well", off, g_well_r);
            g_well_c = mul(g_part_w, end_on).p + rotate(g_part_w.q, off);
        }
    }
}

bool anchor(Vec3& world) {
    if (gateload::ours()) return gateload::anchor(world);
    if (!mine() || !g_place_ok) return false;
    world = barrel() ? g_part_w.p + rotate(g_part_w.q, Vec3{v(breechset::TOP_X_CM) * 0.01f, v(breechset::TOP_Y_CM) * 0.01f, v(breechset::TOP_Z_CM) * 0.01f}) : g_part_w.p;
    return true;
}

void carry_hand(Part part, Vec3& p, Quat& q, bool back) {
    if (gateload::active()) { if (part == Part::SLIDE && !back) gateload::turn_hand(p, q); return; }
    if (!mine() || !g_place_ok || !(part == Part::SLIDE || (part == Part::GRIP && barrel()))) return;
    const Vec3 load = rotate(g_gun_w.q, Vec3{v(breechset::LOAD_X_CM), v(breechset::LOAD_Y_CM), v(breechset::LOAD_Z_CM)});
    const Pose by = mul(g_gun_w, mul(move_now(), inverse(g_gun_w)));   // the part's move, in the world
    const Pose out = mul(back ? inverse(by) : by, {p, q});
    p = out.p + scaled(load, (back ? 0.0f : 0.01f) * smooth(g_load_k));
    q = out.q;
}

bool hand_busy() { return mine() && barrel() && (g_c.held == Held::IN || g_c.held == Held::OUT || g_c.held == Held::CASE); }

namespace {
// the spent case with our own model, so that a live grenade can be drawn at the same time with the gun's own joint (the gun has
// only that one). false = the model does not show (yet): the gun's joint must do
bool our_case(const Pose& at) {
    static Call size("via.Transform", "get_LocalScale", 0);
    Vec3 s{1, 1, 1};
    if (!size.value(gun::now().transform, &s, sizeof s) || !(s.x > 0.01f)) s = {1, 1, 1};
    poolshow::panel(case_piece(), at.p, at.q, s);
    return poolshow::panel_shown(case_piece());
}
void loose_case(const Pose& at) { if (!our_case(at) && !g_round_ok && !g_seating) gunrounds::show_at(0, at, true); }

void barrel_hands(float now) {
    Pose stands{}, there{};
    const bool have = leftgrip::ik_target_left(stands.p, stands.q);
    Pose hand = stands;
    leftgrip::dock_target(hand.p, hand.q);
    g_fingers_ok = have && gunrounds::in_fingers(true, stands, stands, there);
    const Pose grip = mul(inverse(stands), there);   // a round as the fingers hold it, in the hand's own frame
    if (g_fingers_ok) g_fingers = mul(hand, grip);
    if (g_end != nullptr && g_fingers_ok) {
        g_well_d = length(g_fingers.p - g_well_c);
        if (leftgrip::sphere_wanted("well")) pool::ball(pool::ball_slot(pool::WELL, g_well_d < g_well_r), g_well_c, g_well_r, pool::Colour::WELL);
    }
    g_round_ok = g_case_ok = false;
    bool ask = false;
    const float t = now - g_c.t0;
    if (g_c.held == Held::IN) {
        const LoadMoves m = load_moves(t, g_c.swap);
        const Pose beside{{v(breechset::BESIDE_X_CM) * 0.01f, v(breechset::BESIDE_Y_CM) * 0.01f, v(breechset::BESIDE_Z_CM) * 0.01f}, {}};   // the case from the live one
        const Pose line = pulled_out(PULL_M);
        Pose from = mul(g_part_w, g_from_on);
        if (g_c.swap) from = blend(from, mul(line, inverse(beside)), m.case_out);   // the live one makes room for the case
        const float out = PULL_M * (1.0f - m.in), stop = g_c.swap ? IN_HAND_SWAP_M : IN_HAND_M;
        g_round_w = m.in > 0.0f ? pulled_out(out) : blend(from, line, m.on_line);
        const Pose held = m.in > 0.0f && out < stop ? pulled_out(stop) : g_round_w;   // the hand stops behind the barrel, the round goes on
        g_case_w = m.case_out < 1.0f ? pulled_out(PULL_M * m.case_out) : mul(held, beside);
        g_round_ok = true;
        g_case_ok = g_c.swap;
        if (g_riding) { hand = mul(held, g_hand_rel); ask = true; }
    } else if (g_c.held == Held::OUT) {
        const Pose at = pulled_out(PULL_M * smooth(t / CASE_OUT_S));
        (g_c.live_out ? g_round_w : g_case_w) = at;
        (g_c.live_out ? g_round_ok : g_case_ok) = true;
        if (g_riding) { hand = mul(at, g_hand_rel); hand.p = hand.p + rotate(at.q, scaled(g_snap, smooth(t / TAKE_S))); ask = true; }
    }
    if (ask) { g_hand_last = hand; g_return_t0 = now; }
    else if (have && now - g_return_t0 < RETURN_S) { hand = blend(g_hand_last, hand, smooth((now - g_return_t0) / RETURN_S)); ask = true; }   // back to the controller
    g_hand_w = hand;
    if (g_fingers_ok && (g_c.held == Held::LIVE || g_c.held == Held::CASE)) {
        const Pose at = mul(hand, now - g_t0 < TAKE_S ? blend(g_from_hand, grip, smooth((now - g_t0) / TAKE_S)) : grip);
        (g_c.held == Held::LIVE ? g_round_w : g_case_w) = at;
        (g_c.held == Held::LIVE ? g_round_ok : g_case_ok) = true;
    }
    if (ask && leftgrip::ik_left() != nullptr) jointwriter::ask_hand_target(jointwriter::Owner::Breech, leftgrip::ik_left(), hand.p, hand.q);

    // the gun's own joint: the live one, wherever it is; our model: the spent one
    if (g_round_ok) gunrounds::show_at(0, g_round_w, false);
    else if (g_seating) gunrounds::show_at(0, chamber(0), false);
    if (cases_in() > 0) {
        if (g_k > 0.0f && our_case(chamber(0))) gunrounds::hide(0);
        else gunrounds::show_spent(0);
    } else if (emptied() > 0) gunrounds::hide(0);
    if (g_case_ok) loose_case(g_case_w);
    else if (g_fall_t0 >= 0.0f) {
        const float f = now - g_fall_t0;
        if (f >= FALL_S) g_fall_t0 = -1.0f;
        else loose_case({g_fall.p + Vec3{0, -0.5f * FALL_G * f * f, 0}, qnorm(qmul(g_fall.q, axis_turn({1, 0, 0}, FALL_SPIN_DEG_S * f)))});
    }
}

void drum_hands() {
    Pose stands{}, drawn{};
    g_fingers_ok = leftgrip::ik_target_left(stands.p, stands.q);
    if (!leftgrip::dock_target(drawn.p, drawn.q)) drawn = stands;   // a hand docked on the drum is drawn there, its rounds with it
    g_fingers_ok = g_fingers_ok && gunrounds::in_fingers(true, stands, drawn, g_fingers);
    const int cap = gunrounds::count(), empty = emptied();
    for (int i = std::max(0, cap - empty); i < cap; ++i) gunrounds::hide(i);   // what is loaded stays the game's
    if (g_rounds == 0 || !g_fingers_ok) return;
    g_drawn = g_fingers;
    g_drawn_ok = true;
    const int first = std::max(0, cap - empty);
    gunrounds::show_at(first, g_drawn, false);   // the next one to go in, at the fingertips; the others wait in the palm
    const int m = std::min(g_rounds - 1, cap - first - 1);
    for (int a = 0; a < m; ++a) { Pose at{}; if (gunrounds::in_palm(true, stands, drawn, a, m, at)) { gunrounds::show_at(first + 1 + a, at, false); ++g_palm; } }
}
} // namespace

void hands() {
    g_drawn_ok = false;
    g_palm = 0;
    g_well_d = -1.0f;
    if (!mine() || !g_place_ok || (!ready::now().hands_are_players && !hand_busy())) return;
    if (barrel()) barrel_hands(now_s());
    else drum_hands();
}

bool well(Vec3& centre, float& radius_m) {
    if (gateload::ours()) return gateload::well(centre, radius_m);
    if (!mine() || !barrel() || !g_place_ok || g_end == nullptr) return false;
    centre = g_well_c;
    radius_m = g_well_r;
    return true;
}
float well_dist() { return gateload::ours() ? gateload::well_dist() : mine() ? g_well_d : -1.0f; }
bool round_in_hand() { return mine() && (barrel() ? g_c.held != Held::EMPTY : g_rounds > 0); }
bool in_pouch() { return mine() && g_in_pouch; }

bool tube(fingermath::Tube& t) {
    if (!round_in_hand() || !(barrel() ? g_round_ok || g_case_ok : g_drawn_ok)) return false;
    const Pose at = !barrel() ? g_drawn : g_round_ok ? g_round_w : g_case_w;
    const Vec3 a = at.p, b = at.p + rotate(at.q, Vec3{0, 0, barrel() ? GM_ROUND_LEN : HC_ROUND_LEN});
    t = {fingermath::V{a.x, a.y, a.z}, fingermath::V{b.x, b.y, b.z}, barrel() ? GM_ROUND_R : HC_ROUND_R, 0.0f, true};
    return true;
}

std::string state_json() {
    if (!ours()) return ",\"breech\":null";
    if (gateload::ours()) return gateload::state_json();
    char t[600];
    std::snprintf(t, sizeof t,
                  ",\"breech\":{\"kind\":\"%s\",\"found\":%s,\"open\":%s,\"k\":%.3f,\"latch\":%s,\"hand\":\"%s\",\"rounds\":%d,\"in_palm\":%d,\"case_out\":%s,\"our_case\":%s,\"loaded\":%d,\"carried\":%d,\"emptied\":%d,"
                  "\"cases\":%d,\"in_pouch\":%s,\"well_d\":%.3f,\"part_w\":[%.4f,%.4f,%.4f],\"rate\":%.0f,\"fingers_w\":[%.4f,%.4f,%.4f]}",
                  barrel() ? "barrel" : "drum", g_part.ok ? "true" : "false", (barrel() ? g_barrel.open : g_drum.open) ? "true" : "false", g_k, g_barrel.latch ? "true" : "false",
                  barrel() ? HELD_NAME[(int)g_c.held] : g_rounds > 0 ? "rounds" : "empty", barrel() ? (g_round_ok ? 1 : 0) : g_rounds, g_palm, g_case_ok ? "true" : "false",
                  barrel() && poolshow::panel_ready(case_piece()) ? "true" : "false", ammo::loaded(), ammo::carried(), emptied(), cases_in(), g_in_pouch ? "true" : "false", g_well_d, g_part_w.p.x, g_part_w.p.y, g_part_w.p.z, g_rate, g_fingers.p.x, g_fingers.p.y, g_fingers.p.z);
    return t;
}

} // namespace vr8::breech
