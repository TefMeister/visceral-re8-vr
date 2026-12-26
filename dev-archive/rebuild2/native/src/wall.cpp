// wall.cpp -- see wall.h
#define _CRT_SECURE_NO_WARNINGS   // the record uses plain C file calls (as rec.cpp does)
#include "wall.h"
#include "solids.h"
#include "switches.h"

#include "armstretch.h"
#include "base.h"
#include "bridge.h"
#include "gun.h"
#include "jointwriter.h"
#include "leftgrip.h"
#include "paths.h"
#include "pool.h"
#include "puppet.h"
#include "ready.h"
#include "reload.h"
#include "wallmath.h"

#include <algorithm>
#include <cstdio>
#include <ctime>
#include <filesystem>
#include <fstream>
#include <string>

namespace vr8::wall {

namespace {
// ---- the named numbers -----------------------------------------------------------------------------------------
constexpr float HAND_CM = 4.5f;            // the hand ball's radius (wall.txt, 2nd number)
constexpr float ARM_CM = 4.0f;             // the forearm tube's (3rd)
constexpr float PALM_CM = 7.0f;            // the hand ball's middle this far past the wrist (4th)
constexpr float FILE_EVERY_S = 0.5f;          // 2.0 until 2026-12-11: the Collision tab tunes it live
constexpr float SPEED_EASE_S = 0.15f;      // the controllers' speed is smoothed over about this long
constexpr float SPEED_JUMP_M = 0.5f;       // a controller that "moved" more than this in one picture jumped (tracking): speed 0
constexpr float RECORD_NEAR_M = 0.15f;     // pictures with a gap under this are written to the record
constexpr int RECORD_MAX = 200000;         // lines per run
constexpr float MIN_PUSH_M = 0.0005f;      // less than half a millimetre is not asked for
constexpr float MAX_PUSH_M = 0.20f;        // more than this is a reading gone wrong: not asked for
constexpr float REPORT_EVERY_S = 30.0f;
constexpr float SAME_PLACE_M = 0.001f;     // F-592: the target within this of what was asked = our ask was the one written
constexpr float MISS_M = 0.005f;           // ... and a hand further than this from it fell short
constexpr int ARM_BALLS = 3;               // spheres along a forearm in the test mode (plus the hand's)

const wchar_t* const HAND_NAMES[2] = {L"L_Hand", L"R_Hand"};
const wchar_t* const ELBOW_NAMES[2] = {L"L_Forearm", L"R_Forearm"};

unsigned g_generation = ~0u;
MO* g_hand[2]{};
MO* g_elbow[2]{};
bool g_on = true, g_show = false;
float g_hand_m = HAND_CM * 0.01f, g_arm_m = ARM_CM * 0.01f, g_palm_m = PALM_CM * 0.01f;
float g_file_at = -FILE_EVERY_S;
Vec3 g_ctrl_was[2]{};
bool g_ctrl_ok[2]{};
float g_speed[2]{};

// this picture's result, kept for after_flush()
bool g_have = false, g_pushing = false;
wallmath::Arm g_arms[2]{};
wallmath::Out g_out{};
Vec3 g_expect[2]{};
Vec3 g_asked[2]{};                 // F-592: where this file asked each hand's IK target to be
bool g_ask[2]{};                   // ... and whether it asked at all this picture
int g_taken[2]{}, g_missed[2]{}, g_asks[2]{};   // since the last report: asks another part's ask won over / that fell short / all
const char* g_stand_down = "";
// F-691: the wall gives way beside a grip zone (wallmath.h zone_yield)
float g_yield = 1.0f;              // how much of the hand wall's push is kept this picture (1 = all)
Vec3 g_push_was{};                 // what the left hand was moved by in the last picture (the palm as drawn has it in)
int g_yield_frames = 0;            // since the last report: pictures in which a touch was eased or let go for a zone
float g_yield_least = 1.0f;

FILE* g_file = nullptr;
bool g_file_tried = false;
int g_lines = 0;
// the minute's sums for the log
float g_report_at = 0.0f, g_ride_max = 0.0f, g_push_max = 0.0f;
int g_touch_frames = 0, g_frames = 0;

Call& joint_position() { static Call c("via.Joint", "get_Position", 0); return c; }
Call& tf_position() { static Call c("via.Transform", "get_Position", 0); return c; }
Call& tf_rotation() { static Call c("via.Transform", "get_Rotation", 0); return c; }

wallmath::V v(Vec3 a) { return {a.x, a.y, a.z}; }
Vec3 v(wallmath::V a) { return {a.x, a.y, a.z}; }
bool finite(Vec3 a) { return std::isfinite(a.x) && std::isfinite(a.y) && std::isfinite(a.z); }

void read_file(float now) {
    if (now - g_file_at < FILE_EVERY_S) return;
    g_file_at = now;
    float n[5] = {1.0f, HAND_CM, ARM_CM, PALM_CM, 0.0f};
    std::ifstream f(paths::data(L"wall.txt"));
    for (float& x : n) { float r = 0.0f; if (f >> r && std::isfinite(r)) x = r; else break; }
    const bool on = n[0] > 0.5f, show = n[4] > 0.5f;
    const float hand = std::clamp(n[1], 1.0f, 12.0f) * 0.01f, arm = std::clamp(n[2], 1.0f, 12.0f) * 0.01f, palm = std::clamp(n[3], 0.0f, 15.0f) * 0.01f;
    if (on != g_on || show != g_show || hand != g_hand_m || arm != g_arm_m || palm != g_palm_m)
        LOGI("%s wall: %s; the hand ball %.1f cm, the forearm tube %.1f cm, the palm %.1f cm past the wrist; the shapes are %s", TAG,
             on ? "it pushes" : "it only measures", hand * 100.0f, arm * 100.0f, palm * 100.0f, show ? "drawn" : "not drawn");
    g_on = on; g_show = show; g_hand_m = hand; g_arm_m = arm; g_palm_m = palm;
}

void open_record() {
    if (g_file_tried) return;
    g_file_tried = true;
    std::wstring folder = paths::data(L"walkrec");
    std::error_code ec;
    std::filesystem::create_directories(folder, ec);
    wchar_t name[64];
    const std::time_t t = std::time(nullptr);
    std::tm tm{};
    localtime_s(&tm, &t);
    wcsftime(name, 64, L"\\wall-%Y%m%d-%H%M%S.csv", &tm);
    g_file = _wfopen((folder + name).c_str(), L"w");
    if (g_file != nullptr)
        std::fprintf(g_file, "t,pushing,stand_down,gun,touch,gap_hands_cm,gap_lhand_rarm_cm,gap_rhand_larm_cm,push_l_cm,push_r_cm,ride_l_cm,ride_r_cm,speed_l,speed_r,yield\n");
}

// the controllers' own speed, room space (the bridge), smoothed
void speeds(float dt) {
    const bridge::Slot at[2] = {bridge::S_LEFT_AT, bridge::S_RIGHT_AT};
    for (int i = 0; i < 2; ++i) {
        const Vec3 p{bridge::read_at(at[i], 0), bridge::read_at(at[i], 1), bridge::read_at(at[i], 2)};
        float s = 0.0f;
        if (g_ctrl_ok[i] && finite(p)) {
            const float went = length(p - g_ctrl_was[i]);
            s = went < SPEED_JUMP_M ? went / std::max(dt, 0.001f) : 0.0f;
        }
        const float k = std::clamp(dt / SPEED_EASE_S, 0.0f, 1.0f);
        g_speed[i] += (s - g_speed[i]) * k;
        g_ctrl_was[i] = p;
        g_ctrl_ok[i] = finite(p);
    }
}

void draw(const wallmath::Arm arms[2], const Vec3 push[2]) {
    int n = 0;
    for (int i = 0; i < 2; ++i) {
        wallmath::Arm a = arms[i];
        a.wrist = a.wrist + v(push[i]);                       // where the hand ends up (the elbow barely moves)
        if (n < pool::WALL_COUNT) pool::ball(pool::WALL_FIRST + n++, v(wallmath::hand_middle(a, g_palm_m)), g_hand_m, pool::Colour::WALL);
        for (int k = 0; k < ARM_BALLS && n < pool::WALL_COUNT; ++k) {
            const float t = (k + 0.5f) / ARM_BALLS;
            pool::ball(pool::WALL_FIRST + n++, v(a.elbow + (a.wrist - a.elbow) * t), g_arm_m, pool::Colour::WALL);
        }
    }
}
} // namespace

void pose() {
    g_have = false;
    g_pushing = false;
    g_ask[0] = g_ask[1] = false;
    const Vec3 push_was = g_push_was;
    g_push_was = Vec3{0, 0, 0};
    g_yield = 1.0f;
    const auto& player = ready::now();
    const float now = now_s();
    read_file(now);
    if (player.generation != g_generation) {
        g_generation = player.generation;
        for (int i = 0; i < 2; ++i) g_hand[i] = g_elbow[i] = nullptr;
    }
    speeds(ready::pace().dt);
    if (!player.hands_are_players || player.transform == nullptr || !bridge::live()) return;
    for (int i = 0; i < 2; ++i) {
        if (g_hand[i] == nullptr) g_hand[i] = jointwriter::joint_by_name(player.transform, HAND_NAMES[i]);
        if (g_elbow[i] == nullptr) g_elbow[i] = jointwriter::joint_by_name(player.transform, ELBOW_NAMES[i]);
    }
    Vec3 wrist[2]{}, elbow[2]{};
    for (int i = 0; i < 2; ++i)
        if (g_hand[i] == nullptr || g_elbow[i] == nullptr || !joint_position().value(g_hand[i], &wrist[i], sizeof(Vec3)) ||
            !joint_position().value(g_elbow[i], &elbow[i], sizeof(Vec3)) || !finite(wrist[i]) || !finite(elbow[i])) return;
    // F-592: the joints are read BEFORE the rubber arm is written (armstretch.cpp runs after this file), so past the arm's reach
    // the wall judged a hand up to 32 cm short of the one drawn. Both ends of the forearm go where the stretch will draw them
    for (int i = 0; i < 2; ++i) {
        const Vec3 hand_out = armstretch::shift(i == 0, wrist[i]), elbow_out = armstretch::shift(i == 0, elbow[i]);
        wrist[i] = wrist[i] + hand_out;
        elbow[i] = elbow[i] + elbow_out;
    }
    for (int i = 0; i < 2; ++i) g_arms[i] = {v(elbow[i]), v(wrist[i]), g_speed[i]};
    const bool gun_out = gun::now().transform != nullptr;
    const wallmath::Sizes sizes{g_hand_m, g_arm_m, g_palm_m, !gun_out};
    g_out = wallmath::solve(g_arms, sizes);
    g_have = true;

    // when it stands down (it still measures)
    g_stand_down = "";
    leftgrip::find_hand_iks();
    Vec3 unused{};
    const bool held[2] = {jointwriter::asked_hand_target(leftgrip::ik_left(), unused), jointwriter::asked_hand_target(leftgrip::ik_right(), unused)};
    if (!g_on) g_stand_down = "off";
    else if (bridge::flag(bridge::S_LEFT_ASLEEP) || bridge::flag(bridge::S_RIGHT_ASLEEP)) g_stand_down = "asleep";
    else if (leftgrip::docked() != leftgrip::Part::NONE) g_stand_down = "docked";
    else if (!reload::mag_seated()) g_stand_down = "magazine";
    else if (held[0] || held[1]) g_stand_down = "held";      // F-592: a part above this one has placed a hand: our ask would be refused
    else if (gun::game_reloads()) g_stand_down = "reload";   // F-592: the left hand is on the game's reload motion, not on its controller
    else if (puppet::on()) g_stand_down = "puppet";   // 2026-12-05: the app places the left hand (puppet.h)
    Vec3 push[2] = {v(g_out.push[0]), v(g_out.push[1])};
    if (g_stand_down[0] != 0) push[0] = push[1] = Vec3{0, 0, 0};
    // F-691 (2026-12-26): beside a grip zone of the gun in hand the wall gives way, by where the palm would be with no push
    // (the palm as drawn in the last picture, less that picture's push). Both hands' shares: there the hands belong together
    if (gun_out && g_stand_down[0] == 0 && g_out.touch != wallmath::NONE && !switches::off("wallyield")) {
        float gap = 0.0f;
        if (leftgrip::zone_gap(push_was, gap)) g_yield = wallmath::zone_yield(gap);
        if (g_yield < 1.0f) {
            push[0] = Vec3{push[0].x * g_yield, push[0].y * g_yield, push[0].z * g_yield};
            push[1] = Vec3{push[1].x * g_yield, push[1].y * g_yield, push[1].z * g_yield};
            ++g_yield_frames;
            g_yield_least = std::min(g_yield_least, g_yield);
        }
    }
    // 2026-12-22 (RE8-219 F / RE8-238, solids.h): each hand also stops at the shapes on the body and in the world, the hand
    // wall on or off; not while a controller sleeps, the hand is docked on the gun, or the app places it
    if (!switches::off("solids") && !bridge::flag(bridge::S_LEFT_ASLEEP) && !bridge::flag(bridge::S_RIGHT_ASLEEP) && !puppet::on())
        for (int i = 0; i < 2; ++i) {
            if (held[i] || (i == 0 && leftgrip::docked() != leftgrip::Part::NONE)) { solids::push_out(fingermath::V{0, -1000, 0}, 0.0f); continue; }
            const wallmath::V hm = wallmath::hand_middle(g_arms[i], g_palm_m);
            const fingermath::V out = solids::push_out(fingermath::V{hm.x + push[i].x, hm.y + push[i].y, hm.z + push[i].z}, solids::HAND_R_M);
            push[i] = push[i] + Vec3{out.x, out.y, out.z};
        }
    for (int i = 0; i < 2; ++i) {
        g_expect[i] = wrist[i] + push[i];
        const float amount = length(push[i]);
        if (amount < MIN_PUSH_M || amount > MAX_PUSH_M) { g_expect[i] = wrist[i]; push[i] = Vec3{0, 0, 0}; continue; }
        MO* ik = i == 0 ? leftgrip::ik_left() : leftgrip::ik_right();
        MO* target = field_obj(ik, "Target");
        Vec3 tp{};
        Quat tq{};
        if (target == nullptr || !tf_position().value(target, &tp, sizeof tp) || !tf_rotation().value(target, &tq, sizeof tq) || !finite(tp)) {
            g_expect[i] = wrist[i];
            continue;
        }
        jointwriter::ask_hand_target(jointwriter::Owner::Wall, ik, tp + push[i], tq);
        g_asked[i] = tp + push[i];
        g_ask[i] = true;
        g_pushing = true;
        if (i == 0) g_push_was = push[0];
    }
    if (g_show) draw(g_arms, push);
}

bool showing() { return g_show; }

void after_flush() {
    if (!g_have) return;
    const float now = now_s();
    float ride[2] = {0.0f, 0.0f};
    for (int i = 0; i < 2; ++i) {
        Vec3 drawn{};
        if (joint_position().value(g_hand[i], &drawn, sizeof drawn) && finite(drawn)) ride[i] = length(drawn - g_expect[i]);
    }
    ++g_frames;
    // F-592: did the push arrive? Asked of the IK target itself: elsewhere = another part's ask was the one written (its right);
    // there, and the hand not on it = the arm fell short
    for (int i = 0; i < 2; ++i) {
        if (!g_ask[i]) continue;
        ++g_asks[i];
        MO* target = field_obj(i == 0 ? leftgrip::ik_left() : leftgrip::ik_right(), "Target");
        Vec3 at{}, drawn{};
        if (target == nullptr || !tf_position().value(target, &at, sizeof at) || !joint_position().value(g_hand[i], &drawn, sizeof drawn)) continue;
        if (length(at - g_asked[i]) > SAME_PLACE_M) ++g_taken[i];
        else if (length(drawn - at) > MISS_M) ++g_missed[i];
    }
    if (g_pushing) {
        ++g_touch_frames;
        g_ride_max = std::max(g_ride_max, std::max(ride[0], ride[1]));
        g_push_max = std::max(g_push_max, std::max(length(v(g_out.push[0])), length(v(g_out.push[1]))));
    }
    const float nearest = std::min(g_out.gap[0], std::min(g_out.gap[1], g_out.gap[2]));
    if (nearest < RECORD_NEAR_M && g_lines < RECORD_MAX) {
        open_record();
        if (g_file != nullptr) {
            ++g_lines;
            std::fprintf(g_file, "%.3f,%d,%s,%d,%d,%.2f,%.2f,%.2f,%.2f,%.2f,%.2f,%.2f,%.2f,%.2f,%.2f\n", now, g_pushing ? 1 : 0,
                         g_stand_down[0] != 0 ? g_stand_down : "-", gun::now().transform != nullptr ? 1 : 0, (int)g_out.touch,
                         g_out.gap[0] * 100.0f, g_out.gap[1] * 100.0f, g_out.gap[2] * 100.0f,
                         g_pushing ? length(v(g_out.push[0])) * 100.0f : 0.0f, g_pushing ? length(v(g_out.push[1])) * 100.0f : 0.0f,
                         ride[0] * 100.0f, ride[1] * 100.0f, g_speed[0], g_speed[1], g_yield);
            if (g_lines % 200 == 0) std::fflush(g_file);
        }
    }
    if (now - g_report_at >= REPORT_EVERY_S) {
        if (g_touch_frames != 0)
            LOGI("%s wall: in the last %.0f s the hands were held apart in %d of %d pictures; the biggest push %.1f cm; the drawn wrist was at most %.2f cm from where the sums put it", TAG,
                 now - g_report_at, g_touch_frames, g_frames, g_push_max * 100.0f, g_ride_max * 100.0f);
        if (g_asks[0] + g_asks[1] != 0)
            LOGI("%s wall: did the pushes arrive: left %d asked, %d placed by another part, %d fell short; right %d, %d, %d", TAG,
                 g_asks[0], g_taken[0], g_missed[0], g_asks[1], g_taken[1], g_missed[1]);
        if (g_yield_frames != 0)
            LOGI("%s wall: it gave way beside a grip zone in %d pictures (the least push kept: %.0f %%)", TAG, g_yield_frames, g_yield_least * 100.0f);
        g_yield_frames = 0;
        g_yield_least = 1.0f;
        for (int i = 0; i < 2; ++i) g_asks[i] = g_taken[i] = g_missed[i] = 0;
        g_report_at = now;
        g_touch_frames = g_frames = 0;
        g_ride_max = g_push_max = 0.0f;
        if (g_file != nullptr) std::fflush(g_file);
    }
}

} // namespace vr8::wall
