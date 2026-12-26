// reload.cpp -- see reload.h
#define _CRT_SECURE_NO_WARNINGS   // the learned-hold file uses a plain C file call (as leftgrip.cpp does)
#include "reload.h"

#include "floormag.h"
#include "magrelease.h"
#include "reloadparts.h"   // the named numbers, the states and the small maths (split off 2026-12-06)

#include "ammo.h"
#include "armstretch.h"
#include "base.h"
#include "bbutton.h"
#include "breech.h"
#include "bridge.h"
#include "gate.h"
#include "gun.h"
#include "holsters.h"
#include "jointwriter.h"
#include "leftgrip.h"
#include "magtune.h"
#include "paths.h"
#include "pool.h"
#include "puppet.h"
#include "rack.h"
#include "ready.h"
#include "reloadhook.h"

#include <algorithm>
#include <cstdio>
#include <cstring>
#include <fstream>
#include <map>
#include <sstream>
#include <string>

namespace vr8::reload {

namespace {

St g_st = St::SEATED;
Extra g_extra = Extra::NONE;
float g_t0 = 0.0f;
bool g_same = false;             // the magazine out of the gun is the one that was in it (it keeps its own rounds)
bool g_armed = false;            // it has been far enough from the well to go in again
bool g_puppet = false;           // 2026-12-05: the magazine was put into the app's puppet hand (puppet.h)
bool g_auto = false;             // the magazine going in is carried by the hand by itself (the two-magazine swap)
float g_dwell_until = -1.0f;
int g_mag_rounds = 0;            // the rounds in the magazine that is out (when it is the gun's own)
int g_extra_rounds = 0;          // the old magazine's in the palm
// rounds of a magazine that is gone (dropped, let go, its gun put away) go back onto the carried ammo OF THEIR KIND (bank());
// only what the case would not take waits here, per kind, for the next fresh magazine of that kind (2026-12-24; before, one
// number for all guns: pistol rounds became shotgun shells, RE8-251)
std::map<uint32_t, int> g_kept;
uint32_t g_bullet = 0;           // the kind the gun in hand takes (new_gun() banks the gun that left by its own)
Pose g_fall_from, g_insert_from; // FALLING: world; INSERT: in the gun's space
Vec3 g_fall_v{};
int g_fall_rounds = 0;           // what the falling magazine has in it (it lies there with them: DC-008)
// THE PULL IS MEASURED FROM WHERE THE CONTROLLER WAS AT B (Tefa's rack rule of 2026-12-01, the same reason: "with LG
// gripped, motion controller can end up way off from where the ingame hand is"): the docked hand stays where it was
// drawn and moves only by how far the controller has moved since B, in the gun's own space. Without this the hand
// would jump to the controller at B and the magazine would count as pulled out at once.
Vec3 g_well_c{};                 // the well's middle in the world, this frame
float g_well_r = 0.0f;
bool g_well_ok = false;
float g_well_dist = -1.0f;       // the magazine in the hand to the well's middle (-1 = none in the hand)
// 2026-12-06 (Tefa: past the mark "the game takes over and the mag gets pushed in all the way automatically", the hand "held on
// the magazine", then "moves swiftly but smoothly to the real controller"; let go before it: dropped). With a finish mark on
// "mag-insert" a magazine at the well rides its tuned path as far as the CONTROLLER has travelled since (the drawn hand is held
// on it), FINISH takes it home past the mark, then the hand glides back. Without a mark: the quick way in as before.
constexpr const char* GUIDE_MOVE = "mag-insert";
constexpr float GUIDE_EASE = 0.5f;          // per frame: the magazine follows the hand's push along the path
constexpr float GUIDE_LEAVE_M = 0.04f;      // the hand this far off the path's start, pulled back: out of the well again
constexpr float FINISH_SPS = 170.0f;        // the game's finishing, steps a second (a whole 60-step move in about 0.35 s)
constexpr float RETURN_S = 0.25f;           // home: the hand glides back to the controller in this long
float g_s = 0.0f, g_s0 = 0.0f;   // GUIDED / FINISH: the step on the path; where the finishing started
Pose g_held{};                   // the hand as last held on the magazine (where the glide back starts)
Vec3 g_guide_c0{}, g_guide_off0{};  // at the well: the controller and the magazine, gun space (the push = the controller's travel)
float g_return_t0 = -1.0f;
bool g_pull_ok = false;
Pose g_pull_hand0;               // the docked hand at B, in the gun's space
Vec3 g_pull_c0{};                // the real controller at B, in the gun's space
Pose g_extra_fall; float g_extra_fall_t0 = -1.0f; Vec3 g_extra_fall_v{};   // the old magazine let go: falls for FALL_S; RE8-293: thrown with the hand's swing
int g_extra_fall_rounds = 0;

unsigned g_gun_generation = ~0u, g_player_generation = ~0u;
std::string g_gun_id;
MO* g_lhand = nullptr;
bool g_rest_ok = false;
Pose g_rest_local, g_rest2_local, g_seat, g_j2_rel;   // the magazine's own local pose; the second joint's; the seat in the gun's space
bool g_have_j2 = false;
int g_restore = 0;
bool g_hold_ok = false;
Pose g_hold;                     // the magazine in the left hand joint's frame
std::map<std::string, Pose> g_saved_holds;
bool g_holds_read = false;
std::map<std::string, int> g_left_out;   // a gun put away with its magazine out: its id -> 1
bool g_lg_was = false, g_b_was = false, g_in_pouch = false;
float g_well_m = WELL_CM * 0.01f, g_pull_m = PULL_OUT_CM * 0.01f, g_pouch[4] = {POUCH_CM[0] * 0.01f, POUCH_CM[1] * 0.01f, POUCH_CM[2] * 0.01f, POUCH_CM[3] * 0.01f};
float g_file_at = -FILE_EVERY_S;
int g_lines = 0;
unsigned g_blocked_told = 0;

void say(const char* fmt, float a = 0, float b = 0, float c = 0) {
    if (g_lines++ >= MAX_LINES) return;
    char line[260];
    std::snprintf(line, sizeof line, fmt, a, b, c);
    LOGI("%s reload: %s", TAG, line);
}
const char* st_name(St s) {
    switch (s) {
    case St::SEATED: return "seated";
    case St::PULLED: return "released, on the hand";
    case St::IN_HAND: return "in the left hand";
    case St::FALLING: return "falling";
    case St::NOMAG: return "out";
    case St::INSERT: return "going in";
    case St::GUIDED: return "on its path, pushed by the hand";
    case St::FINISH: return "finished by the game";
    }
    return "?";
}
void set_state(St s, const char* why) {
    if (g_lines++ < MAX_LINES) LOGI("%s reload: %s magazine: %s -> %s (%s)", TAG, g_gun_id.c_str(), st_name(g_st), st_name(s), why);
    g_st = s;
    if (s != St::NOMAG) bridge::pulse(0, 0.6f);   // RE8-221: every step of the magazine by hand is felt in the left hand; not its landing (DC-009)
    g_t0 = now_s();
}

// ---- the game, read --------------------------------------------------------------------------------------------
Call& joint_position() { static Call c("via.Joint", "get_Position", 0); return c; }
Call& joint_rotation() { static Call c("via.Joint", "get_Rotation", 0); return c; }
Call& joint_local_position() { static Call c("via.Joint", "get_LocalPosition", 0); return c; }
Call& joint_local_rotation() { static Call c("via.Joint", "get_LocalRotation", 0); return c; }
Call& tf_position() { static Call c("via.Transform", "get_Position", 0); return c; }
Call& tf_rotation() { static Call c("via.Transform", "get_Rotation", 0); return c; }

bool joint_world(MO* j, Pose& out) {
    if (j == nullptr || !joint_position().value(j, &out.p, sizeof out.p) || !joint_rotation().value(j, &out.q, sizeof out.q)) return false;
    out.q = qnorm(out.q);
    return finite(out);
}
bool joint_local(MO* j, Pose& out) {
    if (j == nullptr || !joint_local_position().value(j, &out.p, sizeof out.p) || !joint_local_rotation().value(j, &out.q, sizeof out.q)) return false;
    out.q = qnorm(out.q);
    return finite(out);
}
bool gun_world(Pose& out) {
    MO* tf = gun::now().transform;
    if (tf == nullptr || !tf_position().value(tf, &out.p, sizeof out.p) || !tf_rotation().value(tf, &out.q, sizeof out.q)) return false;
    out.q = qnorm(out.q);
    return finite(out);
}
bool hand_world(Pose& out) { return joint_world(g_lhand, out); }
// WHERE THE HAND JOINT ENDS UP AGAINST THE IK'S TARGET: the hand is placed by moving the left hand IK's target, but this
// file thinks in the hand JOINT (the magazine's hold is measured against it). The two as they stood after last frame's
// last solve are read at the start of each frame and their difference kept, so "the joint here" can be asked for.
// Until it has been read once the two are taken as the same [hypothesis: b178 took the target as the wrist].
bool g_t2j_ok = false;
Pose g_t2j;                      // the hand joint in the target's frame
void measure_target(const Pose& hand) {
    MO* target = field_obj(leftgrip::ik_left(), "Target");
    Pose t{};
    if (target == nullptr || !tf_position().value(target, &t.p, sizeof t.p) || !tf_rotation().value(target, &t.q, sizeof t.q)) return;
    t.q = qnorm(t.q);
    const Pose d = rel(t, hand);
    if (!finite(d) || length(d.p) > 0.15f) return;
    if (!g_t2j_ok && g_lines++ < MAX_LINES)
        LOGI("%s reload: the left hand joint sits %.3f %.3f %.3f from its IK target (turn %.3f %.3f %.3f %.3f)", TAG, d.p.x, d.p.y, d.p.z, d.q.x, d.q.y, d.q.z, d.q.w);
    g_t2j = d;
    g_t2j_ok = true;
}
void ask_hand(const Pose& joint_pose) {
    const Pose t = g_t2j_ok ? mul(joint_pose, inverse(g_t2j)) : joint_pose;
    jointwriter::ask_hand_target(jointwriter::Owner::Reload, leftgrip::ik_left(), t.p, t.q);
}
// the hand while a released magazine rides it: the docked hand moved by the controller's travel since B
bool pulled_hand(const Pose& gun_pose, Pose& out) {
    Vec3 c{};
    if (!g_pull_ok || !leftgrip::real_left_hand(c)) return false;
    const Vec3 moved = rotate(conjugate(gun_pose.q), c - gun_pose.p) - g_pull_c0;
    out = mul(gun_pose, Pose{g_pull_hand0.p + moved, g_pull_hand0.q});
    return finite(out);
}

bool managed() {
    const auto& g = gun::now();
    return g.kind != nullptr && g.kind->reload == gun::Reload::MAG && g.magazine != nullptr && g.transform != nullptr &&
           ready::now().hands_are_players && bridge::live();
}

// ---- files -----------------------------------------------------------------------------------------------------
void read_file(float now) {
    if (now - g_file_at < FILE_EVERY_S) return;
    g_file_at = now;
    float v[6] = {WELL_CM, PULL_OUT_CM, POUCH_CM[0], POUCH_CM[1], POUCH_CM[2], POUCH_CM[3]};
    std::ifstream f(paths::data(L"reload.txt"));
    for (float& x : v) { float r = 0.0f; if (f >> r && std::isfinite(r)) x = r; else break; }
    const float well = std::clamp(v[0], 2.0f, 30.0f) * 0.01f, pull = std::clamp(v[1], 2.0f, 30.0f) * 0.01f;
    const float pouch[4] = {std::clamp(v[2], -60.0f, 60.0f) * 0.01f, std::clamp(v[3], -120.0f, 0.0f) * 0.01f,
                            std::clamp(v[4], -60.0f, 60.0f) * 0.01f, std::clamp(v[5], 5.0f, 40.0f) * 0.01f};
    if (well != g_well_m || pull != g_pull_m || std::memcmp(pouch, g_pouch, sizeof pouch) != 0)
        say("the well takes a magazine within %.0f cm, a released one is out at %.0f cm, the pouch is %.0f cm big now", well * 100.0f, pull * 100.0f, pouch[3] * 100.0f);
    g_well_m = well;
    g_pull_m = pull;
    std::memcpy(g_pouch, pouch, sizeof pouch);
}

// the hand's hold of this gun's magazine, kept from the first time the hand sat docked under it ("maghold <gun> ...")
void read_holds() {
    if (g_holds_read) return;
    g_holds_read = true;
    std::ifstream f(paths::data(L"reload-learned.txt"));
    std::string line;
    while (std::getline(f, line)) {
        std::istringstream in(line);
        std::string what, gun;
        Pose h;
        if (in >> what >> gun >> h.p.x >> h.p.y >> h.p.z >> h.q.x >> h.q.y >> h.q.z >> h.q.w && what == "maghold") { h.q = qnorm(h.q); g_saved_holds[gun] = h; }
    }
}
void save_hold(const std::string& gun, const Pose& h) {
    g_saved_holds[gun] = h;
    FILE* f = _wfopen(paths::data(L"reload-learned.txt").c_str(), L"a");
    if (f == nullptr) return;
    std::fprintf(f, "maghold %s %.5f %.5f %.5f %.6f %.6f %.6f %.6f\n", gun.c_str(), h.p.x, h.p.y, h.p.z, h.q.x, h.q.y, h.q.z, h.q.w);
    std::fclose(f);
}

// ---- the rounds (the writes go through the gate) ---------------------------------------------------------------
int kept() { auto it = g_kept.find(g_bullet); return it != g_kept.end() ? it->second : 0; }
void bank(int n) {
    if (n <= 0) return;
    const uint32_t id = g_bullet;
    gate::ask(gate::Kind::Reload, [id, n]() {
        if (const int went = ammo::give_to_carried(id, n); went < n) g_kept[id] += n - went;
        ammo::tell_display();
    });
}
bool still_in_hand(const std::string& id) { const auto* k = gun::now().kind; return k != nullptr && id == k->id; }   // a request is made a frame after it is asked (DC-010)
void take_rounds_out() {
    const int loaded = std::max(0, ammo::loaded());
    const int chamber = loaded > 0 ? 1 : 0;          // a round stays in the chamber (b178 CHAMBER_ROUND)
    int from_carried = 0;
    const int held = rack::take_back(&from_carried);   // a rack still due: its rounds leave with their magazine
    g_mag_rounds = loaded - chamber + held + from_carried;
    gate::ask(gate::Kind::Reload, [chamber, from_carried, gun = g_gun_id]() {
        if (!still_in_hand(gun)) return;
        const int was = ammo::loaded();
        // out of the carried ammo into the (empty) gun and out again below, in one request: the game never sees it loaded
        if (from_carried > 0 && ammo::load_from_carried(from_carried) != from_carried) LOGW("%s reload: the magazine was counted with %d round(s) of the carried ammo, but they were not all there", TAG, from_carried);
        ammo::set_loaded(chamber);
        if (was >= 0) rack::ours(ammo::loaded() - was);   // 2026-12-23: not a shot
        ammo::tell_display();
    });
    say("the magazine leaves with %.0f round(s), %.0f stays in the chamber (carried %.0f)", (float)g_mag_rounds, (float)chamber, (float)ammo::carried());
}
void seat_rounds(bool fresh, int own_rounds) {
    int give = own_rounds;
    if (fresh) { give = kept(); g_kept.erase(g_bullet); }
    const uint32_t id = g_bullet;
    gate::ask(gate::Kind::Reload, [fresh, give, id, gun = g_gun_id]() {
        if (!still_in_hand(gun)) { if (const int went = ammo::give_to_carried(id, give); went < give) g_kept[id] += give - went; return; }
        const int chamber = std::max(0, ammo::loaded());
        const int cap = ammo::capacity();
        int in = give;
        if (cap > 0 && chamber + in > cap) {
            const int over = chamber + in - cap;
            in = cap - chamber;
            if (const int went = ammo::give_to_carried(id, over); went < over) g_kept[id] += over - went;
        }
        if (chamber == 0 && rack::wanted()) {   // RE8-223, shape B: nothing goes into the gun until the part is worked
            const int top_up = fresh ? std::clamp(cap - std::max(0, in), 0, std::max(0, ammo::carried())) : 0;
            rack::owe(std::max(0, in), top_up);
            bridge::pulse(1, 0.7f);
            LOGI("%s reload: a %s magazine is in an EMPTY gun: %d round(s) wait for the rack (%d of its own or kept, %d from the carried, capacity %d)", TAG,
                 fresh ? "fresh" : "kept", std::max(0, in) + top_up, std::max(0, in), top_up, cap);
            return;
        }
        ammo::set_loaded(chamber + std::max(0, in));
        const int took = fresh ? ammo::fill_from_carried() : 0;
        ammo::tell_display();
        bridge::pulse(1, 0.7f);   // RE8-221: the gun hand feels the magazine seat
        LOGI("%s reload: a %s magazine is in: %d round(s) now (%d of its own or kept, %d from the carried, %d was in the chamber, capacity %d)", TAG,
             fresh ? "fresh" : "kept", ammo::loaded(), std::max(0, in), took, chamber, cap);
    });
}

// the well: zones.json's "well" for this gun (an offset in the gun's own axes from the magazine's seat, and a size),
// else reload.txt's size around the seat itself
void place_well(const Pose& gun_pose, const Pose& seat) {
    Vec3 off{0, 0, 0};
    float r = 0.0f;
    if (leftgrip::zone_numbers("well", off, r)) { g_well_c = seat.p + rotate(gun_pose.q, off); g_well_r = r; }
    else { g_well_c = seat.p; g_well_r = g_well_m; }
    g_well_ok = true;
}

Pose default_hold() { return {{DEFAULT_HOLD[0], DEFAULT_HOLD[1], DEFAULT_HOLD[2]}, from_ypr(DEFAULT_HOLD[3], DEFAULT_HOLD[4], DEFAULT_HOLD[5])}; }
const Pose& base_hold() { static Pose d = default_hold(); return g_hold_ok ? g_hold : d; }
// 2026-12-16 (RE8-151 / RE8-152, magtune.h): the measured hold and the built-in second place, each times the app's shift
Pose hold() { const auto h = magtune::held(g_gun_id, {base_hold().p, base_hold().q}); return {h.p, h.q}; }
Pose spare_off() { const auto s = magtune::spare(g_gun_id, {{SPARE_OFF_M[0], SPARE_OFF_M[1], SPARE_OFF_M[2]}, {0, 0, 0, 1}}); return {s.p, s.q}; }

// the left controller in the pouch spot (room space, as the bridge hands it over)
bool pouch_room(Vec3& spot) {   // RE8-155's rule, shared with the weapon holsters since 2026-12-17 (holsters.h)
    return holsters::body_spot(g_pouch[0], g_pouch[1], g_pouch[2], spot);
}
// 2026-12-13 (RE8-144, Tefa: the AMMO trip "comes back with no ammo in hand", and "with LG already held, when not gripping any
// part of a weapon, should automatically put ammo in hand"): the hand coming INTO the pouch with LG already held counts as a
// press there (g_pouch_entered), and the pouch says in the log when the hand comes in and goes out, and why a press missed.
bool g_pouch_entered = false;
float g_pouch_d = -1.0f;            // the left controller's distance from the pouch's middle (m), -1 = not known
const char* g_pouch_why = "";       // why the pouch cannot be reached now ("" = it can)
void track_pouch() {
    Vec3 spot{};
    const Vec3 left{bridge::read_at(bridge::S_LEFT_AT, 0), bridge::read_at(bridge::S_LEFT_AT, 1), bridge::read_at(bridge::S_LEFT_AT, 2)};
    const bool was = g_in_pouch;
    g_pouch_entered = false;
    g_pouch_d = -1.0f;
    g_pouch_why = puppet::on() ? "the app holds the left hand (HAND ON or a move)" : bridge::flag(bridge::S_LEFT_ASLEEP) ? "the left controller is asleep"
                : ready::now().screen_open ? "one of the game's screens is open" : !pouch_room(spot) ? "the headset could not be read" : "";
    if (*g_pouch_why != 0) { g_in_pouch = false; return; }   // a puppet hand is never at the pouch (step 1)
    const float d = dist(left, spot);
    g_pouch_d = d;
    if (!g_in_pouch && d < g_pouch[3]) g_in_pouch = true;
    else if (g_in_pouch && d > g_pouch[3] * POUCH_LEAVE_K) g_in_pouch = false;
    static int pouch_told = 0;   // (the reload log has a line cap: the pouch's comings and goings take at most 40 of them)
    if (g_in_pouch != was) g_pouch_entered = g_in_pouch;
    if (g_in_pouch != was && pouch_told++ < 40) {
        say(g_in_pouch ? "the left hand is in the pouch (%.0f cm from its middle, it is %.0f cm big)" : "the left hand left the pouch (%.0f cm from its middle, it is %.0f cm big)", d * 100.0f, g_pouch[3] * 100.0f);
    }
}

void drop_extra(const Pose& hand, bool have_hand) {
    if (g_extra == Extra::NONE) return;
    if (g_extra == Extra::SPARE) say("the spare is let go: back in the pouch");
    else {
        bank(g_extra_rounds);
        say("the old magazine is let go: it falls (its %.0f round(s) go back to the carried ammo)", (float)g_extra_rounds);
        if (have_hand) { g_extra_fall = mul(hand, hold()); g_extra_fall_t0 = now_s(); g_extra_fall_rounds = g_extra_rounds; g_extra_fall_v = floormag::throw_speed(); }
    }
    g_extra = Extra::NONE;
    g_extra_rounds = 0;
}

void new_gun() {
    const auto& g = gun::now();
    // the gun that left: a magazine not in it is remembered as out; the rounds of one that was out, wherever it was (in the
    // hand, on its way back in, the old one in the palm after a swap), go back to the carried ammo (RE8-252: some were lost)
    if (g_mag_rounds + g_extra_rounds > 0) {
        if (g_lines++ < MAX_LINES) LOGI("%s reload: the %s left the hand in the middle of a reload: %d round(s) go back to the carried ammo", TAG, g_gun_id.c_str(), g_mag_rounds + g_extra_rounds);
        bank(g_mag_rounds + g_extra_rounds);
    }
    if (!g_gun_id.empty() && g_st != St::SEATED) {
        if (g_st != St::INSERT) g_left_out[g_gun_id] = 1;
        if (g_lines++ < MAX_LINES) LOGI("%s reload: the %s left the hand with its magazine %s", TAG, g_gun_id.c_str(), st_name(g_st));
    }
    g_gun_generation = g.generation;
    g_gun_id = g.kind != nullptr ? g.kind->id : "";
    g_puppet = false;
    g_st = St::SEATED;
    g_extra = Extra::NONE;
    g_extra_fall_t0 = -1.0f;
    g_rest_ok = false;
    g_restore = 0;
    g_auto = false;
    g_dwell_until = -1.0f;
    g_mag_rounds = g_extra_rounds = 0;
    g_bullet = ammo::bullet();
    read_holds();
    auto it = g_saved_holds.find(g_gun_id);
    g_hold_ok = it != g_saved_holds.end();
    if (g_hold_ok) g_hold = it->second;
    if (!g_gun_id.empty() && g_left_out.count(g_gun_id) != 0) {
        g_st = St::NOMAG;
        if (g_lines++ < MAX_LINES) LOGI("%s reload: the %s comes back without a magazine in it (as it was put away)", TAG, g_gun_id.c_str());
    }
}

// the magazine's own pose while it sits in the gun: asked once per gun, while seated and untouched
void capture_rest(const Pose& gun_pose) {
    const auto& g = gun::now();
    Pose world{}, world2{};
    if (!joint_local(g.magazine, g_rest_local) || !joint_world(g.magazine, world)) return;
    g_seat = rel(gun_pose, world);
    g_have_j2 = g.magazine2 != nullptr && joint_local(g.magazine2, g_rest2_local) && joint_world(g.magazine2, world2);
    if (g_have_j2) g_j2_rel = rel(world, world2);
    g_rest_ok = true;
    if (g_lines++ < MAX_LINES)
        LOGI("%s reload: the %s's magazine sits at %.3f %.3f %.3f in the gun's space%s; the hand's hold of it is %s", TAG, g_gun_id.c_str(),
             g_seat.p.x, g_seat.p.y, g_seat.p.z, g_have_j2 ? " (the second magazine joint rides along)" : "", g_hold_ok ? "this gun's kept one" : "the stand-in until the hand has sat docked under it once");
}
} // namespace

bool in_pouch() { return g_in_pouch && managed(); }
bool pouch_spot(Vec3& room, float& radius_m) { radius_m = g_pouch[3]; return pouch_room(room); }
bool mag_seated() { return g_st == St::SEATED || !managed(); }

bool mag_hand_target(const Vec3& off, Vec3& p, Quat& q) {
    Pose gun_pose{};
    if (!managed() || !g_rest_ok || !gun_world(gun_pose)) return false;
    Pose m = mul(gun_pose, g_seat);
    m.p = m.p + rotate(gun_pose.q, off);
    const Pose joint = mul(m, inverse(hold()));
    const Pose t = g_t2j_ok ? mul(joint, inverse(g_t2j)) : joint;
    p = t.p;
    q = t.q;
    return finite(t);
}
void puppet_take() {
    if (!managed() || !g_rest_ok || g_st != St::SEATED) { say("the app's move: the magazine is not seated in a gun reloaded by hand: nothing taken"); return; }
    take_rounds_out();
    g_same = true;
    g_armed = false;
    g_pull_ok = false;
    g_puppet = true;
    leftgrip::release("the app's move takes the magazine");
    set_state(St::IN_HAND, "the app's move: the magazine is in the puppet hand");
}
void puppet_seat(const char* why) {
    if (!g_puppet) return;
    g_puppet = false;
    if (g_st != St::IN_HAND && g_st != St::PULLED) return;
    seat_rounds(false, g_mag_rounds);
    g_mag_rounds = 0;
    g_restore = RESTORE_FRAMES;
    set_state(St::SEATED, why);
}
bool well(Vec3& centre_world, float& radius_m) {
    if (!managed() || !g_well_ok) return false;
    centre_world = g_well_c;
    radius_m = g_well_r;
    return true;
}
float well_dist() { return managed() ? g_well_dist : -1.0f; }
float path_step() { return managed() && (g_st == St::GUIDED || g_st == St::FINISH) ? g_s : -1.0f; }
int state_code() { return (managed() ? (int)g_st : 0) + (g_extra == Extra::SPARE ? 10 : g_extra == Extra::OLD ? 20 : 0); }

namespace {
// the guided way in (2026-12-06): where a magazine is on the path, and the ways in and home
Vec3 off_of(const Pose& gun_pose, const Pose& seat, const Pose& m) { return rotate(conjugate(gun_pose.q), m.p - seat.p); }
Pose on_path(const Pose& gun_pose, const Pose& seat, float s) { return {seat.p + rotate(gun_pose.q, puppet::track_point(GUIDE_MOVE, s)), seat.q}; }
void home() { seat_rounds(!g_same, g_mag_rounds); g_mag_rounds = 0; g_restore = RESTORE_FRAMES; g_left_out.erase(g_gun_id); }
int look_rounds() { return g_same ? g_mag_rounds : std::max(1, ammo::capacity()); }   // RE8-225: a fresh one is full; its rounds are only counted once it is home
// the magazine that was in the gun or the hand drops from there; its rounds go back to the carried ammo
void drop_mag(const Pose& from, const char* why) { g_fall_from = from; g_fall_v = floormag::throw_speed(); g_fall_rounds = look_rounds(); bank(g_mag_rounds); g_mag_rounds = 0; set_state(St::FALLING, why); }
// a magazine in the hand at the well: on its path when the track has a finish mark (not for the app's own move), else in
void go_in(const Pose& gun_pose, const Pose& seat, const Pose& in_hand, const char* why) {
    const auto v = puppet::track_view(GUIDE_MOVE);
    if (!g_puppet && v.ok && v.finish > 0.0f) {
        float d = 0.0f;
        Vec3 c{};
        g_s = puppet::track_nearest(GUIDE_MOVE, off_of(gun_pose, seat, in_hand), d);
        g_guide_off0 = puppet::track_point(GUIDE_MOVE, g_s);   // the push starts where it sits on the path, not in the palm
        g_guide_c0 = leftgrip::real_left_hand(c) ? rotate(conjugate(gun_pose.q), c - gun_pose.p) : Vec3{0, 0, 0};
        set_state(St::GUIDED, "at the well: on its tuned path, pushed by the hand up to the finish mark");
        return;
    }
    g_insert_from = rel(gun_pose, in_hand);
    g_auto = false;
    set_state(St::INSERT, why);
}
} // namespace
int rounds_out() { return !managed() || g_st == St::SEATED || g_st == St::NOMAG ? -1 : g_st == St::FALLING ? g_fall_rounds : look_rounds(); }

void frame() {
    reloadhook::place();
    const auto& player = ready::now();
    const auto& g = gun::now();
    const float now = now_s();
    if (player.generation != g_player_generation) {
        g_player_generation = player.generation; g_lhand = nullptr;
        // 2026-12-23: the plugin outlives a load (rack.cpp has the same rule): rounds of dropped magazines and "this gun was
        // put away without its magazine" belong to the player they happened to. After a load the save's own gun came back
        // with no magazine in it, and the next fresh one got 3 rounds that save never had [verified-live, simulator, n=1].
        if (!g_kept.empty() || g_mag_rounds != 0 || g_extra_rounds != 0 || !g_left_out.empty())
            LOGI("%s reload: a new player (a load): %d round(s) out of the gun and %d missing magazine(s) of the old one are let go", TAG, g_mag_rounds + g_extra_rounds, (int)g_left_out.size());
        g_kept.clear();
        g_mag_rounds = g_extra_rounds = 0;
        g_left_out.clear();
        g_st = St::SEATED;       // or new_gun() below counts the old gun's magazine again
        g_extra = Extra::NONE;
    }
    if (g.generation != g_gun_generation) new_gun();
    const bool ours = managed();
    reloadhook::block(g.kind != nullptr && ((g.kind->reload == gun::Reload::MAG && g.magazine != nullptr) || breech::works()) && bridge::live() && bridge::flag(bridge::S_ACTIVE));
    const unsigned blocked = reloadhook::blocked();
    if (blocked != 0 && g_blocked_told == 0) say("the game's own reload was skipped for the first time");
    g_blocked_told = blocked;
    const bool lg = leftgrip::grip_held(), b = bridge::flag(bridge::S_R_B);   // 2026-12-05: the app's grip while puppet is on
    const magrelease::Asked mag_ask = magrelease::rule().step(g.kind == nullptr || g.kind->shape == gun::Shape::PISTOL, bbutton::managing() ? bbutton::tapped() : b && !g_b_was, bridge::flag(bridge::S_L_TRIGGER), leftgrip::docked() == leftgrip::Part::MAG || leftgrip::docked() == leftgrip::Part::MAG_HC, lg, switches::off("ltrelease"));
    const bool lg_pressed = lg && !g_lg_was, b_pressed = mag_ask.release;   // 2026-12-26 (RE8-286, magrelease.h): a long gun's magazine goes by the LEFT TRIGGER with the left hand on it; B (its tap, bbutton.h) only on pistols
    g_lg_was = lg;
    g_b_was = b;
    if (!ours) return;
    if (g_bullet == 0) g_bullet = ammo::bullet();   // not known yet when the gun came
    read_file(now);
    pool::want_mag_copy();
    if (g_lhand == nullptr) g_lhand = jointwriter::joint_by_name(player.transform, L"L_Hand");
    Pose gun_pose{}, hand{};
    if (!gun_world(gun_pose)) return;
    const bool have_hand = hand_world(hand);
    if (have_hand) measure_target(hand);
    if (!g_rest_ok && g_st == St::SEATED) capture_rest(gun_pose);
    if (!g_rest_ok) {
        // a gun that came back without its magazine: its seat is not known until one has sat in it; the first seat
        // then is taken at the magazine joint as the game holds it now
        Pose world{};
        if (g_st == St::NOMAG && joint_local(g.magazine, g_rest_local) && joint_world(g.magazine, world)) { g_seat = rel(gun_pose, world); g_rest_ok = true; g_have_j2 = false; }
        else return;
    }
    track_pouch();
    const Pose seat = mul(gun_pose, g_seat);
    const leftgrip::Part docked = leftgrip::docked();
    const bool on_mag = docked == leftgrip::Part::MAG || docked == leftgrip::Part::MAG_HC;

    // the hand's hold of the magazine: measured while the hand sits docked under the seated magazine (the joints as
    // they were DRAWN last frame are still standing at this point of the frame)
    if (g_st == St::SEATED && on_mag && lg && have_hand) {
        Pose mag{};
        if (joint_world(g.magazine, mag)) {
            const Pose h = rel(hand, mag);
            if (finite(h) && length(h.p) < 0.25f) {
                const bool first = !g_hold_ok;
                g_hold = h;
                g_hold_ok = true;
                if (first) { save_hold(g_gun_id, h); say("the hand's hold of this gun's magazine is kept now (%.3f %.3f %.3f from the hand joint)", h.p.x, h.p.y, h.p.z); }
            }
        }
    }
    Pose pulled{};
    const bool have_pulled = g_st == St::PULLED && pulled_hand(gun_pose, pulled);
    magtune::fade(have_pulled ? dist(mul(pulled, base_hold()).p, seat.p) / std::max(0.01f, g_pull_m) : 1.0f);   // the seat wins at the seat
    const Pose in_hand = have_pulled ? mul(pulled, hold()) : have_hand ? mul(hand, hold()) : seat;   // where a magazine in the hand is
    place_well(gun_pose, seat);
    const float d_seat = dist(in_hand.p, seat.p);                    // how far a released magazine has been pulled
    const float d_well = dist(in_hand.p, g_well_c);                  // how far a magazine in the hand is from the well's middle
    const bool in_well = d_well < g_well_r;
    g_well_dist = (g_st == St::IN_HAND || g_st == St::PULLED || (g_st == St::NOMAG && g_extra == Extra::OLD)) && have_hand ? d_well : -1.0f;
    const bool can_grab = (lg_pressed || (lg && g_pouch_entered)) && g_in_pouch && docked == leftgrip::Part::NONE;
    if (lg_pressed && !g_in_pouch && g_pouch_d >= 0.0f && g_pouch_d < g_pouch[3] * 3.0f)   // a near miss: say how near
        say("LG pressed near the pouch but not in it: %.0f cm from its middle, it is %.0f cm big", g_pouch_d * 100.0f, g_pouch[3] * 100.0f);
    if (lg_pressed && *g_pouch_why != 0) {
        static int told = 0;
        if (told++ < 5) say(puppet::on() ? "LG pressed: the pouch cannot be reached now: the app holds the left hand (HAND ON or a move)"
                          : bridge::flag(bridge::S_LEFT_ASLEEP) ? "LG pressed: the pouch cannot be reached now: the left controller is asleep"
                          : "LG pressed: the pouch cannot be reached now: the headset could not be read");
    }
    if (can_grab) say(lg_pressed ? "the pouch: LG pressed in it (state %.0f, extra %.0f)" : "the pouch: the hand came in with LG held (state %.0f, extra %.0f)", (float)(int)g_st, (float)(int)g_extra);

    switch (g_st) {
    case St::SEATED:
        if (b_pressed && now >= g_dwell_until) {
            if (!mag_ask.by_trigger) bbutton::flick();   // Tefa 2026-12-22: "right thumb has to do a little flick when let go" (B's tap, bbutton.h)
            take_rounds_out();
            g_same = true;
            g_armed = false;
            if (on_mag && lg) {
                Vec3 c{};
                g_pull_ok = have_hand && leftgrip::real_left_hand(c);
                if (g_pull_ok) { g_pull_hand0 = rel(gun_pose, hand); g_pull_c0 = rotate(conjugate(gun_pose.q), c - gun_pose.p); }
                else say("B with the hand docked, but the hand or the controller could not be read: the hand goes to the controller");
                leftgrip::release("B: the magazine comes out onto the hand");
                set_state(St::PULLED, g_extra == Extra::SPARE ? "B with the hand docked and a spare in it" : "B with the hand docked under it");
            } else {
                drop_mag(seat, "B with no hand under it: it drops"); g_fall_v = Vec3{0, 0, 0};   // out of the gun, not out of a hand: no throw
            }
            break;
        }
        if (can_grab && g_extra == Extra::NONE) {
            const int carried = ammo::carried();
            if (carried == 0 && kept() == 0) say("LG at the pouch: no rounds carried, no spare");
            else if (!pool::mag_copy_ready()) say("LG at the pouch: the second magazine is not made yet (the pool is still at it): try again in a moment");
            else { g_extra = Extra::SPARE; g_extra_rounds = 0; say("LG at the pouch: a SPARE magazine in the left hand, the gun's still seated (carried %.0f)", (float)carried); }
        }
        // the hand with the spare comes to the gun's magazine: it docks under it without a fresh press
        if (g_extra == Extra::SPARE && lg && docked == leftgrip::Part::NONE) {
            const leftgrip::Part in = leftgrip::hand_in();
            if (in == leftgrip::Part::MAG || in == leftgrip::Part::MAG_HC) leftgrip::take_now();
        }
        break;
    case St::PULLED:
        if (!lg) {
            if (d_seat < g_pull_m) {
                seat_rounds(false, g_mag_rounds);
                g_mag_rounds = 0;
                g_restore = RESTORE_FRAMES;
                set_state(St::SEATED, "let go before it was out: it is back in");
            } else {
                drop_mag(in_hand, "let go: it drops");
            }
        } else if (d_seat > g_pull_m) {
            if (g_extra == Extra::SPARE) {
                // THE SWAP: the spare goes in by itself, the one that came out stays in the palm
                g_insert_from = rel(gun_pose, mul(in_hand, spare_off()));
                g_extra = Extra::OLD;
                g_extra_rounds = g_mag_rounds;
                g_mag_rounds = 0;
                g_same = false;
                g_auto = true;
                set_state(St::INSERT, "pulled out with a spare in the hand: the spare goes in by itself, the old one stays in the palm");
            } else {
                set_state(St::IN_HAND, "pulled out");
            }
        }
        break;
    case St::IN_HAND:
        if (!g_puppet && !g_armed && d_well > g_well_r + ARM_EXTRA_M) g_armed = true;   // a move on the slider is its own way in
        if (!lg) {
            drop_mag(in_hand, "left grip let go: it drops");
        } else if (g_armed && in_well) {
            go_in(gun_pose, seat, in_hand, "at the well: it goes in");
        }
        break;
    case St::FALLING:
        if (now - g_t0 > FALL_S) set_state(St::NOMAG, "it is gone");
        [[fallthrough]];
    case St::NOMAG:
        if (g_extra == Extra::SPARE) {   // 2026-12-24 (RE8-253): B away from the gun with a spare in the hand: once the old one is gone the spare IS the magazine in the hand
            if (!lg || g_st != St::NOMAG) break;
            g_extra = Extra::NONE;
            g_same = false;
            g_armed = true;
            g_mag_rounds = 0;
            set_state(St::IN_HAND, "the gun has none now: the spare in the hand is its next magazine");
        } else if (can_grab) {
            if (g_extra == Extra::OLD) break;                        // the old one is in that hand: it goes in at the well (below)
            const int carried = ammo::carried();
            if (carried == 0 && kept() == 0) { say("LG at the pouch: no rounds carried, no magazine"); break; }
            g_same = false;
            g_armed = true;
            g_mag_rounds = 0;
            set_state(St::IN_HAND, "LG at the pouch: a fresh magazine in the left hand");
        } else if (g_extra == Extra::OLD && lg && in_well) {
            // the gun has none and the old one is in the palm: it goes back in with its own rounds
            g_mag_rounds = g_extra_rounds;
            g_extra = Extra::NONE;
            g_extra_rounds = 0;
            g_same = true;
            go_in(gun_pose, seat, in_hand, "the old magazine at the well of a gun with none: it goes in");
        }
        break;
    case St::INSERT:
        if (now - g_t0 >= INSERT_S) {
            home();
            if (g_auto) g_dwell_until = now + DWELL_S;
            g_auto = false;
            set_state(St::SEATED, "it is home");
        }
        break;
    case St::GUIDED: {
        float d = 0.0f;
        Vec3 c{};
        const Vec3 off_h = leftgrip::real_left_hand(c) ? g_guide_off0 + (rotate(conjugate(gun_pose.q), c - gun_pose.p) - g_guide_c0) : off_of(gun_pose, seat, in_hand);
        const float s_h = puppet::track_nearest(GUIDE_MOVE, off_h, d);
        const auto v = puppet::track_view(GUIDE_MOVE);
        if (!lg) {   // before the finish mark: it drops (Tefa's "a")
            drop_mag(on_path(gun_pose, seat, g_s), "left grip let go before the finish mark: it drops");
        } else if (!v.ok || v.finish <= 0.0f) {
            go_in(gun_pose, seat, on_path(gun_pose, seat, g_s), "the path or its finish mark went away: it goes in");
        } else {
            g_s += (s_h - g_s) * GUIDE_EASE;
            if (g_s >= v.finish) { g_s0 = g_s; set_state(St::FINISH, "past the finish mark: the game pushes it home"); }
            else if (s_h <= 0.01f && d > GUIDE_LEAVE_M) { g_armed = false; set_state(St::IN_HAND, "pulled back out of the well"); }
        }
        break;
    }
    case St::FINISH: {   // whatever the hand does now: the game takes it home along the rest of the path
        const auto v = puppet::track_view(GUIDE_MOVE);
        g_s = g_s0 + (now - g_t0) * FINISH_SPS;
        if (!v.ok || g_s >= (float)v.steps) {
            home();
            g_return_t0 = now;
            set_state(St::SEATED, "it is home, finished by the game; the hand glides back to the controller");
        }
        break;
    }
    }
    if (g_extra != Extra::NONE && !lg && g_st != St::INSERT && g_st != St::FINISH) drop_extra(hand, have_hand);
}

void pose() {
    if (!managed() || !g_rest_ok) return;
    using jointwriter::Owner;
    const auto& g = gun::now();
    const float now = now_s();
    Pose gun_pose{}, hand{};
    if (!gun_world(gun_pose)) return;
    bool have_hand = hand_world(hand);             // the hand as praydog's layer placed it this frame
    if (have_hand) hand.p = hand.p + armstretch::shift(true, hand.p);   // ... and as the rubber arm will draw it
    const Pose ctl = hand;                         // (the controller's: the glide back after a finished way in ends there)
    const bool have_ctl = have_hand;
    const Pose seat = mul(gun_pose, g_seat);
    auto write = [&](const Pose& m) {
        jointwriter::ask_joint_world(Owner::Reload, g.magazine, m.p, m.q);
        jointwriter::ask_joint_scale(Owner::Reload, g.magazine, Vec3{1, 1, 1});
        if (g_have_j2) {
            const Pose m2 = mul(m, g_j2_rel);
            jointwriter::ask_joint_world(Owner::Reload, g.magazine2, m2.p, m2.q);
            jointwriter::ask_joint_scale(Owner::Reload, g.magazine2, Vec3{1, 1, 1});
        }
    };
    Pose pulled{};
    const bool have_pulled = g_st == St::PULLED && pulled_hand(gun_pose, pulled);
    if (have_pulled) { hand = pulled; ask_hand(pulled); }
    // DOCKED, NOT YET B: the hand is drawn where the dock holds it, not at the controller (the dock's ask lands at the
    // flush, after this is read), so what the palm carries goes by the dock's target (Tefa 2026-12-02 23:5x, b204:
    // "when my left hand docks on mag1, then the hand stays docked but the mag follows motion controller")
    Pose dock{};
    const bool have_dock = !have_pulled && leftgrip::dock_target(dock.p, dock.q);
    if (have_dock) hand = g_t2j_ok ? mul(dock, g_t2j) : dock;
    // 2026-12-05 (puppet.h): the app's hand is drawn where the puppet's ask puts it at the flush, as a docked one is
    Pose pup{};
    if (!have_pulled && !have_dock && puppet::left_target(pup.p, pup.q)) { hand = g_t2j_ok ? mul(pup, g_t2j) : pup; have_hand = true; }
    Pose palm = have_hand || have_pulled || have_dock ? mul(hand, hold()) : seat;   // the first place in the palm
    bool gun_mag_in_palm = false;
    switch (g_st) {
    case St::SEATED:
        if (g_restore > 0) {
            --g_restore;
            jointwriter::ask_joint_local(Owner::Reload, g.magazine, g_rest_local.p, g_rest_local.q);
            jointwriter::ask_joint_scale(Owner::Reload, g.magazine, Vec3{1, 1, 1});
            if (g_have_j2) {
                jointwriter::ask_joint_local(Owner::Reload, g.magazine2, g_rest2_local.p, g_rest2_local.q);
                jointwriter::ask_joint_scale(Owner::Reload, g.magazine2, Vec3{1, 1, 1});
            }
        }
        if (g_return_t0 >= 0.0f) {   // home after the game finished it: the hand glides back to the controller
            float k = (now - g_return_t0) / RETURN_S;
            if (k >= 1.0f || !have_ctl) g_return_t0 = -1.0f;
            else { k = k * k * (3.0f - 2.0f * k); ask_hand(mix(g_held, ctl, k)); }
        }
        // after the spare went in by itself the hand stays under it for a moment
        if (now < g_dwell_until) {
            palm = mul(seat, inverse(spare_off()));   // as at the end of its way in: the new one in the second place
            ask_hand(mul(palm, inverse(hold())));
        }
        break;
    case St::PULLED:
    case St::IN_HAND:
        if (have_hand || have_pulled) { write(palm); gun_mag_in_palm = true; }
        break;
    case St::FALLING: {
        const float t = now - g_t0;
        Pose m = g_fall_from;
        m.p = m.p + scaled(g_fall_v, t) + Vec3{0, -0.5f * GRAVITY * t * t, 0};
        if (t <= FALL_S && floormag::reached(m.p)) { floormag::land(m.p, m.q, g_fall_rounds); g_t0 = now - FALL_S - 1.0f; }   // 2026-12-22: it lies there; this one is gone
        write(m);
        break;
    }
    case St::NOMAG:
        jointwriter::ask_joint_scale(Owner::Reload, g.magazine, Vec3{GONE_SCALE, GONE_SCALE, GONE_SCALE});
        if (g_have_j2) jointwriter::ask_joint_scale(Owner::Reload, g.magazine2, Vec3{GONE_SCALE, GONE_SCALE, GONE_SCALE});
        break;
    case St::GUIDED:
    case St::FINISH: {   // on its path, the hand held on it (and still held while the game finishes it)
        const Pose m = on_path(gun_pose, seat, g_s);
        write(m);
        g_held = mul(m, inverse(hold()));
        ask_hand(g_held);
        palm = m;
        gun_mag_in_palm = true;
        break;
    }
    case St::INSERT: {
        float k = std::clamp((now - g_t0) / INSERT_S, 0.0f, 1.0f);
        k = k * k * (3.0f - 2.0f * k);
        const Pose m = mix(mul(gun_pose, g_insert_from), seat, k);
        write(m);
        if (g_auto) {
            // the hand carries it up: where the hand would be with this magazine in its second place
            ask_hand(mul(mul(m, inverse(spare_off())), inverse(hold())));
            palm = mul(m, inverse(spare_off()));
        }
        break;
    }
    }
    // the other magazine in the palm (the pool's second magazine)
    if (g_extra == Extra::SPARE) {
        const Pose s = mul(palm, spare_off());
        const int cap = ammo::capacity();
        pool::mag_copy(s.p, s.q, cap > 0 ? cap : 1);
    } else if (g_extra == Extra::OLD) {
        const Pose s = gun_mag_in_palm ? mul(palm, spare_off()) : palm;
        pool::mag_copy(s.p, s.q, g_extra_rounds);
    } else if (g_extra_fall_t0 >= 0.0f) {
        const float t = now - g_extra_fall_t0;
        const Vec3 at = g_extra_fall.p + scaled(g_extra_fall_v, t) + Vec3{0, -0.5f * GRAVITY * t * t, 0};
        if (t > FALL_S) g_extra_fall_t0 = -1.0f;
        else if (floormag::reached(at)) { floormag::land(at, g_extra_fall.q, g_extra_fall_rounds); g_extra_fall_t0 = -1.0f; }
        else pool::mag_copy(at, g_extra_fall.q, g_extra_fall_rounds);
    }
    // the tuning spheres: the pouch and the well
    Vec3 spot{}, world{};
    if (leftgrip::sphere_wanted("pouch") && pouch_room(spot) && leftgrip::room_to_world(spot, world)) pool::ball(pool::POUCH, world, g_pouch[3], pool::Colour::HOLSTER);
    place_well(gun_pose, seat);
    if (leftgrip::sphere_wanted("well")) pool::ball(pool::ball_slot(pool::WELL, leftgrip::hand_inside(g_well_c, g_well_r)), g_well_c, g_well_r, pool::Colour::WELL);
}

} // namespace vr8::reload
