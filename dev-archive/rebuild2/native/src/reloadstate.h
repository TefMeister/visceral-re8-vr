// reloadstate.h -- rebuild 2 (split off reload.cpp 2026-12-29, F-703 / RE8-342, move-only): THE MAGAZINE'S STATE AND ITS SMALL
// HELPERS, shared by reload.cpp (frame(): the buttons, the pouch, the steps) and reloadpose.cpp (pose(): the magazine, the
// spare, the hand). Nobody else includes this file; what other files may ask is in reload.h.
#pragma once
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
#include "sides.h"
#include "switches.h"

#include <algorithm>
#include <cstdio>
#include <cstring>
#include <fstream>
#include <map>
#include <sstream>
#include <string>

namespace vr8::reload::own {


inline St g_st = St::SEATED;
inline Extra g_extra = Extra::NONE;
inline float g_t0 = 0.0f;
inline bool g_same = false;             // the magazine out of the gun is the one that was in it (it keeps its own rounds)
inline bool g_armed = false;            // it has been far enough from the well to go in again
inline bool g_puppet = false;           // 2026-12-05: the magazine was put into the app's puppet hand (puppet.h)
inline bool g_auto = false;             // the magazine going in is carried by the hand by itself (the two-magazine swap)
inline float g_dwell_until = -1.0f;
inline int g_mag_rounds = 0;            // the rounds in the magazine that is out (when it is the gun's own)
inline int g_extra_rounds = 0;          // the old magazine's in the palm
// rounds of a magazine that is gone (dropped, let go, its gun put away) go back onto the carried ammo OF THEIR KIND (bank());
// only what the case would not take waits here, per kind, for the next fresh magazine of that kind (2026-12-24; before, one
// number for all guns: pistol rounds became shotgun shells, RE8-251)
inline std::map<uint32_t, int> g_kept;
inline uint32_t g_bullet = 0;           // the kind the gun in hand takes (new_gun() banks the gun that left by its own)
inline Pose g_fall_from, g_insert_from; // FALLING: world; INSERT: in the gun's space
inline Vec3 g_fall_v{};
inline int g_fall_rounds = 0;           // what the falling magazine has in it (it lies there with them: DC-008)
// THE PULL IS MEASURED FROM WHERE THE CONTROLLER WAS AT B (Tefa's rack rule of 2026-12-01, the same reason: "with LG
// gripped, motion controller can end up way off from where the ingame hand is"): the docked hand stays where it was
// drawn and moves only by how far the controller has moved since B, in the gun's own space. Without this the hand
// would jump to the controller at B and the magazine would count as pulled out at once.
inline Vec3 g_well_c{};                 // the well's middle in the world, this frame
inline float g_well_r = 0.0f;
inline bool g_well_ok = false;
inline float g_well_dist = -1.0f;       // the magazine in the hand to the well's middle (-1 = none in the hand)
// 2026-12-06 (Tefa: past the mark "the game takes over and the mag gets pushed in all the way automatically", the hand "held on
// the magazine", then "moves swiftly but smoothly to the real controller"; let go before it: dropped). With a finish mark on
// "mag-insert" a magazine at the well rides its tuned path as far as the CONTROLLER has travelled since (the drawn hand is held
// on it), FINISH takes it home past the mark, then the hand glides back. Without a mark: the quick way in as before.
constexpr const char* GUIDE_MOVE = "mag-insert";
constexpr float GUIDE_EASE = 0.5f;          // per frame: the magazine follows the hand's push along the path
constexpr float GUIDE_LEAVE_M = 0.04f;      // the hand this far off the path's start, pulled back: out of the well again
constexpr float FINISH_SPS = 170.0f;        // the game's finishing, steps a second (a whole 60-step move in about 0.35 s)
constexpr float RETURN_S = 0.25f;           // home: the hand glides back to the controller in this long
inline float g_s = 0.0f, g_s0 = 0.0f;   // GUIDED / FINISH: the step on the path; where the finishing started
inline Pose g_held{};                   // the hand as last held on the magazine (where the glide back starts)
inline Vec3 g_guide_c0{}, g_guide_off0{};  // at the well: the controller and the magazine, gun space (the push = the controller's travel)
inline float g_return_t0 = -1.0f;
inline bool g_pull_ok = false;
inline Pose g_pull_hand0;               // the docked hand at B, in the gun's space
inline Vec3 g_pull_c0{};                // the real controller at B, in the gun's space
// 2026-12-29 (RE8-353): the drawn hand GLIDES where the magazine's hold is not where the hand was drawn: at B from the look of the two-handed
// grip onto the magazine, and once it is out from the pulled place to the controller. Gun space; the magazine itself never jumps.
constexpr float HAND_EASE_S = 0.12f;
inline Pose g_ease_from;
inline float g_ease_t0 = -1.0f;
inline float eased(float now) {         // 0 at the start .. 1 done (and the glide is over)
    if (g_ease_t0 < 0.0f) return 1.0f;
    const float t = (now - g_ease_t0) / HAND_EASE_S;
    if (t >= 1.0f || t < 0.0f) { g_ease_t0 = -1.0f; return 1.0f; }
    return t * t * (3.0f - 2.0f * t);
}
// F-766: while the hand glides (and one frame on: frame() reads the hand as last drawn) the magazine's place is not the player's doing
inline bool gliding(float now) { return g_ease_t0 >= 0.0f && now >= g_ease_t0 && now - g_ease_t0 < HAND_EASE_S + 0.04f; }
inline Pose g_extra_fall; inline float g_extra_fall_t0 = -1.0f; inline Vec3 g_extra_fall_v{};   // the old magazine let go: falls for FALL_S; RE8-293: thrown with the hand's swing
inline int g_extra_fall_rounds = 0;

inline unsigned g_gun_generation = ~0u, g_player_generation = ~0u;
inline std::string g_gun_id;
inline MO* g_whand = nullptr;           // the work hand's wrist joint (sides.h), and which hand that was looked up for
inline int g_whand_side = -1;
inline bool g_rest_ok = false;
inline Pose g_rest_local, g_rest2_local, g_seat, g_j2_rel;   // the magazine's own local pose; the second joint's; the seat in the gun's space
inline bool g_have_j2 = false;
inline const char* g_draw = "never";   // 2026-12-29: did pose() get to the magazine this frame, or why not (evp_state.json "magdraw")
inline int g_restore = 0;
inline bool g_hold_ok = false;
inline Pose g_hold;                     // the magazine in the left hand joint's frame
inline std::map<std::string, Pose> g_saved_holds;
inline bool g_holds_read = false;
inline std::map<std::string, int> g_left_out;   // a gun put away with its magazine out: its id -> 1
inline bool g_lg_was = false, g_b_was = false, g_in_pouch = false;
inline float g_well_m = WELL_CM * 0.01f, g_pull_m = PULL_OUT_CM * 0.01f, g_pouch[4] = {POUCH_CM[0] * 0.01f, POUCH_CM[1] * 0.01f, POUCH_CM[2] * 0.01f, POUCH_CM[3] * 0.01f};
inline float g_file_at = -FILE_EVERY_S;
inline int g_lines = 0;
inline unsigned g_blocked_told = 0;

inline void say(const char* fmt, float a = 0, float b = 0, float c = 0) {
    if (g_lines++ >= MAX_LINES) return;
    char line[260];
    std::snprintf(line, sizeof line, fmt, a, b, c);
    LOGI("%s reload: %s", TAG, line);
}
inline const char* st_name(St s) {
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
inline void set_state(St s, const char* why) {
    if (g_lines++ < MAX_LINES) LOGI("%s reload: %s magazine: %s -> %s (%s)", TAG, g_gun_id.c_str(), st_name(g_st), st_name(s), why);
    g_st = s;
    if (s != St::NOMAG) bridge::pulse(sides::work_hand().hand, 0.6f);   // RE8-221: every step of the magazine by hand is felt in the hand that does it; not its landing (DC-009)
    g_t0 = now_s();
}

// ---- the game, read --------------------------------------------------------------------------------------------
inline Call& joint_position() { static Call c("via.Joint", "get_Position", 0); return c; }
inline Call& joint_rotation() { static Call c("via.Joint", "get_Rotation", 0); return c; }
inline Call& joint_local_position() { static Call c("via.Joint", "get_LocalPosition", 0); return c; }
inline Call& joint_local_rotation() { static Call c("via.Joint", "get_LocalRotation", 0); return c; }
inline Call& tf_position() { static Call c("via.Transform", "get_Position", 0); return c; }
inline Call& tf_rotation() { static Call c("via.Transform", "get_Rotation", 0); return c; }

inline bool joint_world(MO* j, Pose& out) {
    if (j == nullptr || !joint_position().value(j, &out.p, sizeof out.p) || !joint_rotation().value(j, &out.q, sizeof out.q)) return false;
    out.q = qnorm(out.q);
    return finite(out);
}
inline bool joint_local(MO* j, Pose& out) {
    if (j == nullptr || !joint_local_position().value(j, &out.p, sizeof out.p) || !joint_local_rotation().value(j, &out.q, sizeof out.q)) return false;
    out.q = qnorm(out.q);
    return finite(out);
}
inline bool gun_world(Pose& out) {
    MO* tf = gun::now().transform;
    if (tf == nullptr || !tf_position().value(tf, &out.p, sizeof out.p) || !tf_rotation().value(tf, &out.q, sizeof out.q)) return false;
    out.q = qnorm(out.q);
    return finite(out);
}
inline bool hand_world(Pose& out) { return joint_world(g_whand, out); }
// WHERE THE HAND JOINT ENDS UP AGAINST THE IK'S TARGET: the hand is placed by moving the left hand IK's target, but this
// file thinks in the hand JOINT (the magazine's hold is measured against it). The two as they stood after last frame's
// last solve are read at the start of each frame and their difference kept, so "the joint here" can be asked for.
// Until it has been read once the two are taken as the same [hypothesis: b178 took the target as the wrist].
inline bool g_t2j_ok = false;
inline Pose g_t2j;                      // the hand joint in the target's frame
inline void measure_target(const Pose& hand) {
    MO* target = field_obj(leftgrip::ik_work(), "Target");
    Pose t{};
    if (target == nullptr || !tf_position().value(target, &t.p, sizeof t.p) || !tf_rotation().value(target, &t.q, sizeof t.q)) return;
    t.q = qnorm(t.q);
    const Pose d = rel(t, hand);
    if (!finite(d) || length(d.p) > 0.15f) return;
    if (!g_t2j_ok && g_lines++ < MAX_LINES)
        LOGI("%s reload: the work hand joint sits %.3f %.3f %.3f from its IK target (turn %.3f %.3f %.3f %.3f)", TAG, d.p.x, d.p.y, d.p.z, d.q.x, d.q.y, d.q.z, d.q.w);
    g_t2j = d;
    g_t2j_ok = true;
}
inline void ask_hand(const Pose& joint_pose) {
    const Pose t = g_t2j_ok ? mul(joint_pose, inverse(g_t2j)) : joint_pose;
    jointwriter::ask_hand_target(jointwriter::Owner::Reload, leftgrip::ik_work(), t.p, t.q);
}
// the hand while a released magazine rides it: the docked hand moved by the controller's travel since B
inline bool pulled_hand(const Pose& gun_pose, Pose& out) {
    Vec3 c{};
    if (!g_pull_ok || !leftgrip::real_work_hand(c)) return false;
    const Vec3 moved = rotate(conjugate(gun_pose.q), c - gun_pose.p) - g_pull_c0;
    out = mul(gun_pose, Pose{g_pull_hand0.p + moved, g_pull_hand0.q});
    return finite(out);
}

inline bool managed() {
    const auto& g = gun::now();
    return g.kind != nullptr && g.kind->reload == gun::Reload::MAG && g.magazine != nullptr && g.transform != nullptr &&
           ready::now().hands_are_players && bridge::live();
}

// ---- files -----------------------------------------------------------------------------------------------------
inline void read_file(float now) {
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
inline void read_holds() {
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
inline void save_hold(const std::string& gun, const Pose& h) {
    g_saved_holds[gun] = h;
    FILE* f = _wfopen(paths::data(L"reload-learned.txt").c_str(), L"a");
    if (f == nullptr) return;
    std::fprintf(f, "maghold %s %.5f %.5f %.5f %.6f %.6f %.6f %.6f\n", gun.c_str(), h.p.x, h.p.y, h.p.z, h.q.x, h.q.y, h.q.z, h.q.w);
    std::fclose(f);
}

// ---- the rounds (the writes go through the gate) ---------------------------------------------------------------
inline int kept() { auto it = g_kept.find(g_bullet); return it != g_kept.end() ? it->second : 0; }
inline void bank(int n) {
    if (n <= 0) return;
    const uint32_t id = g_bullet;
    gate::ask(gate::Kind::Reload, [id, n]() {
        if (const int went = ammo::give_to_carried(id, n); went < n) g_kept[id] += n - went;
        ammo::tell_display();
    });
}
inline bool still_in_hand(const std::string& id) { const auto* k = gun::now().kind; return k != nullptr && id == k->id; }   // a request is made a frame after it is asked (DC-010)
inline void take_rounds_out() {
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
inline void seat_rounds(bool fresh, int own_rounds) {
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
            bridge::pulse(sides::gun_hand().hand, 0.7f);
            LOGI("%s reload: a %s magazine is in an EMPTY gun: %d round(s) wait for the rack (%d of its own or kept, %d from the carried, capacity %d)", TAG,
                 fresh ? "fresh" : "kept", std::max(0, in) + top_up, std::max(0, in), top_up, cap);
            return;
        }
        ammo::set_loaded(chamber + std::max(0, in));
        const int took = fresh ? ammo::fill_from_carried() : 0;
        ammo::tell_display();
        bridge::pulse(sides::gun_hand().hand, 0.7f);   // RE8-221: the gun hand feels the magazine seat
        LOGI("%s reload: a %s magazine is in: %d round(s) now (%d of its own or kept, %d from the carried, %d was in the chamber, capacity %d)", TAG,
             fresh ? "fresh" : "kept", ammo::loaded(), std::max(0, in), took, chamber, cap);
    });
}

// the well: zones.json's "well" for this gun (an offset in the gun's own axes from the magazine's seat, and a size),
// else reload.txt's size around the seat itself
inline void place_well(const Pose& gun_pose, const Pose& seat) {
    Vec3 off{0, 0, 0};
    float r = 0.0f;
    if (leftgrip::zone_numbers("well", off, r)) { g_well_c = seat.p + rotate(gun_pose.q, sides::fit(off)); g_well_r = r; }
    else { g_well_c = seat.p; g_well_r = g_well_m; }
    g_well_ok = true;
}

inline Pose default_hold() { return {{DEFAULT_HOLD[0], DEFAULT_HOLD[1], DEFAULT_HOLD[2]}, from_ypr(DEFAULT_HOLD[3], DEFAULT_HOLD[4], DEFAULT_HOLD[5])}; }
inline const Pose& base_hold() { static Pose d = default_hold(); return g_hold_ok ? g_hold : d; }
// 2026-12-16 (RE8-151 / RE8-152, magtune.h): the measured hold and the built-in second place, each times the app's shift
// 2026-12-30 (sides.h): both are kept for a gun in the RIGHT hand. For one in the left they are mirrored: across the GUN's middle, so
// through the turn the magazine sits in the gun with (the magazine joint's own axes need not be the gun's)
inline Pose sit() { return {{0, 0, 0}, g_seat.q}; }
inline Pose fit(const Pose& a) { return {sides::fit(a.p), sides::fit(a.q)}; }
inline Pose fit_hold(const Pose& h) { return sides::flipped() ? mul(fit(mul(h, inverse(sit()))), sit()) : h; }
inline Pose fit_on_mag(const Pose& s) { return sides::flipped() ? mul(inverse(sit()), mul(fit(mul(sit(), mul(s, inverse(sit())))), sit())) : s; }
inline Pose kept_hold() { const auto h = magtune::held(g_gun_id, {base_hold().p, base_hold().q}); return {h.p, h.q}; }
inline Pose hold() { return fit_hold(kept_hold()); }
inline Pose spare_off() { const auto s = magtune::spare(g_gun_id, {{SPARE_OFF_M[0], SPARE_OFF_M[1], SPARE_OFF_M[2]}, {0, 0, 0, 1}}); return fit_on_mag({s.p, s.q}); }
// the magazine's way in (tracks.json, the gun's axes), for the side the gun is on
inline Vec3 way_point(float s) { return sides::fit(puppet::track_point(GUIDE_MOVE, s)); }
inline float way_nearest(const Vec3& off, float& d) { return puppet::track_nearest(GUIDE_MOVE, sides::fit(off), d); }

// the work hand's controller in the pouch spot (room space, as the bridge hands it over)
inline bool pouch_room(Vec3& spot) {   // RE8-155's rule, shared with the weapon holsters since 2026-12-17 (holsters.h)
    return holsters::body_spot(sides::body_side(g_pouch[0]), g_pouch[1], g_pouch[2], spot);
}
// 2026-12-13 (RE8-144, Tefa: the AMMO trip "comes back with no ammo in hand", and "with LG already held, when not gripping any
// part of a weapon, should automatically put ammo in hand"): the hand coming INTO the pouch with LG already held counts as a
// press there (g_pouch_entered), and the pouch says in the log when the hand comes in and goes out, and why a press missed.
inline bool g_pouch_entered = false;
inline float g_pouch_d = -1.0f;            // the left controller's distance from the pouch's middle (m), -1 = not known
inline const char* g_pouch_why = "";       // why the pouch cannot be reached now ("" = it can)
inline void track_pouch() {
    Vec3 spot{};
    const sides::Side& side = sides::work_hand();
    const Vec3 at{bridge::read_at(side.at, 0), bridge::read_at(side.at, 1), bridge::read_at(side.at, 2)};
    const bool was = g_in_pouch;
    g_pouch_entered = false;
    g_pouch_d = -1.0f;
    g_pouch_why = leftgrip::app_has_hand() ? "the app holds the left hand (HAND ON or a move)" : bridge::flag(side.asleep) ? "that hand's controller is asleep"
                : ready::now().screen_open ? "one of the game's screens is open" : !pouch_room(spot) ? "the headset could not be read" : "";
    if (*g_pouch_why != 0) { g_in_pouch = false; return; }   // a puppet hand is never at the pouch (step 1)
    const float d = dist(at, spot);
    g_pouch_d = d;
    if (!g_in_pouch && d < g_pouch[3]) g_in_pouch = true;
    else if (g_in_pouch && d > g_pouch[3] * POUCH_LEAVE_K) g_in_pouch = false;
    static int pouch_told = 0;   // (the reload log has a line cap: the pouch's comings and goings take at most 40 of them)
    if (g_in_pouch != was) g_pouch_entered = g_in_pouch;
    if (g_in_pouch != was && pouch_told++ < 40) {
        say(g_in_pouch ? "the left hand is in the pouch (%.0f cm from its middle, it is %.0f cm big)" : "the left hand left the pouch (%.0f cm from its middle, it is %.0f cm big)", d * 100.0f, g_pouch[3] * 100.0f);
    }
}

inline void drop_extra(const Pose& hand, bool have_hand) {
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

inline void new_gun() {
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
inline void capture_rest(const Pose& gun_pose) {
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

inline Pose on_path(const Pose& gun_pose, const Pose& seat, float s) { return {seat.p + rotate(gun_pose.q, way_point(s)), seat.q}; }

} // namespace vr8::reload::own
