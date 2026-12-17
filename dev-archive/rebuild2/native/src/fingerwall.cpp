// fingerwall.cpp -- see fingerwall.h
#include "fingerwall.h"

#include "base.h"
#include "fingermath.h"
#include "fingersettings.h"
#include "jointwriter.h"
#include "paths.h"
#include "pool.h"
#include "ready.h"
#include "switches.h"
#include "wall.h"

#include <cmath>
#include <cstdio>
#include <share.h>
#include <string>

namespace vr8::fingerwall {

namespace {
using namespace fingermath;
// 2026-12-17 (RE8-164 stage 2): the sizes, the two bend limits and the air are fingerwall.txt's, through ONE table
// (fingersettings.h), so Tefa dials them on the Collision tab; b249's numbers are that table's fallbacks
namespace S = fingersettings;
float g_set[S::COUNT] = {};
bool g_set_ok = false;
float g_set_at = -1000.0f;
// (REACH_M, 0.60 m: hands further apart than this are not measured, is fingerwall.txt's now, 1 m: reach_m(). Tefa
// 2026-12-17: "a stretched hand out in front needs to collide with the tip of the weapon")
constexpr float SAY_AGAIN_S = 1.0f;        // one log line per finger per touch, not one per frame
constexpr int MAX_LINES = 300;
// ---- the bend (stage 3) ----
// take 0.35 of what clears the overlap a frame (two fingers answering the same overlap: 0.7 together, never past it);
// at most 3 degrees a frame; 2 mm of air kept before running back; back 0.25 of the spare air, at most 2 degrees a
// frame; the touched point moves 1.25 x the knuckle's own lever (the two joints after it add to it); nearer the
// knuckle than 1.5 cm a bend cannot clear it; the way out 0.25 or less along the bend's movement: not bent
constexpr BendRule BEND{0.35f, 3.0f, 2.0f, 0.25f, 2.0f, 1.25f, 0.015f, 0.25f};
// a finger gives way this far, then the rest is the hand's push (stage 4). The thumb far less (Tefa 2026-12-16 on b243,
// 50 degrees: "thumb does bend way too far both in and out", "other fingers seem to be fine")
// (BEND_MAX, 50 degrees a finger and 12 the thumb, is fingerwall.txt's now: bend_max())
constexpr float BEND_SHARE[BONES] = {1.0f, 0.8f, 0.6f};
constexpr float BEND_ASK_MIN = 0.2f;       // under this the finger is left alone

const wchar_t* const FINGER_JOINTS[2][FINGERS][BONES] = {
    {{L"L_IndexF1", L"L_IndexF2", L"L_IndexF3"}, {L"L_MiddleF1", L"L_MiddleF2", L"L_MiddleF3"}, {L"L_RingF1", L"L_RingF2", L"L_RingF3"},
     {L"L_PinkyF1", L"L_PinkyF2", L"L_PinkyF3"}, {L"L_Thumb1", L"L_Thumb2", L"L_Thumb3"}},
    {{L"R_IndexF1", L"R_IndexF2", L"R_IndexF3"}, {L"R_MiddleF1", L"R_MiddleF2", L"R_MiddleF3"}, {L"R_RingF1", L"R_RingF2", L"R_RingF3"},
     {L"R_PinkyF1", L"R_PinkyF2", L"R_PinkyF3"}, {L"R_Thumb1", L"R_Thumb2", L"R_Thumb3"}},
};
const wchar_t* const WRIST[2] = {L"L_Hand", L"R_Hand"};
const wchar_t* const ELBOW[2] = {L"L_Forearm", L"R_Forearm"};
const char* const FINGER_WORD[FINGERS] = {"index finger", "middle finger", "ring finger", "little finger", "thumb"};
const char* const SHAPE_WORD[SHAPES] = {"index knuckle", "index middle", "index tip", "middle knuckle", "middle middle", "middle tip",
                                        "ring knuckle", "ring middle", "ring tip", "little knuckle", "little middle", "little tip",
                                        "thumb base", "thumb middle", "thumb tip", "palm", "forearm"};

unsigned g_generation = ~0u;
MO* g_finger[2][FINGERS][BONES]{};
MO* g_wrist[2]{};
MO* g_elbow[2]{};
bool g_found = false, g_missing_told = false, g_have = false;
Gaps g_gaps[2]{};
bool g_inside[2][FINGERS]{};
float g_said_at[2][FINGERS]{};
int g_lines = 0;
float g_bend[2][FINGERS]{};                // degrees, drawn next frame
bool g_gone[2][FINGERS]{};
float g_along[2][FINGERS]{}, g_lever[2][FINGERS]{};   // the last bend sum's inputs, for the trace
// ---- the trace (2026-12-16 night: the twitch Tefa still sees on b246 is not understood; the state file's 4 readings a
// second cannot show it). EVERY frame with a finger nearer than TRACE_NEAR_MM or bent, one line to fingertrace.csv in
// the data folder: the time, then for each hand and finger its gap (mm), the shape it was measured to, its bend
// (degrees), the way out along the bend (-1..1) and its lever (mm). A new file each game start; capped. Switch
// "fingertrace" in off.txt.
constexpr float TRACE_NEAR_MM = 8.0f;
constexpr int TRACE_MAX_LINES = 60000, TRACE_FLUSH_LINES = 90;

// fingerwall.txt, twice a second: every number clamped to its row's ends; one log line when any changed
void read_settings() {
    const float now = now_s();
    if (now - g_set_at < S::FILE_EVERY_S) return;
    g_set_at = now;
    float v[S::COUNT];
    for (int i = 0; i < S::COUNT; ++i) v[i] = S::TABLE[i].fallback;
    if (FILE* in = _wfopen(paths::data(S::FILE_NAME).c_str(), L"r"); in != nullptr) {
        for (int i = 0; i < S::COUNT; ++i) {
            float x = 0.0f;
            if (std::fscanf(in, "%f", &x) != 1 || !std::isfinite(x)) break;
            v[i] = x < S::TABLE[i].lo ? S::TABLE[i].lo : x > S::TABLE[i].hi ? S::TABLE[i].hi : x;
        }
        std::fclose(in);
    }
    bool changed = !g_set_ok;
    for (int i = 0; i < S::COUNT; ++i) if (v[i] != g_set[i]) { changed = true; g_set[i] = v[i]; }
    g_set_ok = true;
    if (changed)
        LOGI("%s fingerwall: fingerwall.txt: knuckle %.1f, middle %.1f, tip %.1f, thumb %.1f, palm %.1f, forearm %.1f mm; a finger bends up to %.0f deg, the thumb %.0f (knuckle air %.1f mm)", TAG,
             g_set[S::KNUCKLE_MM], g_set[S::MIDDLE_MM], g_set[S::TIP_MM], g_set[S::THUMB_MM], g_set[S::PALM_MM], g_set[S::FOREARM_MM],
             g_set[S::BEND_MAX_DEG], g_set[S::THUMB_BEND_MAX_DEG], g_set[S::KNUCKLE_AIR_MM]);
    if (changed)
        LOGI("%s fingerwall: air kept, knuckle %.1f, middle %.1f, tip %.1f, thumb %.1f, palm %.1f, forearm %.1f mm; hands checked within %.0f cm", TAG,
             g_set[S::KNUCKLE_AIR_MM], g_set[S::MIDDLE_AIR_MM], g_set[S::TIP_AIR_MM], g_set[S::THUMB_AIR_MM], g_set[S::PALM_AIR_MM],
             g_set[S::FOREARM_AIR_MM], g_set[S::REACH_CM]);
}
Sizes sizes() {
    return {g_set[S::KNUCKLE_MM] * 0.001f, g_set[S::MIDDLE_MM] * 0.001f, g_set[S::TIP_MM] * 0.001f, g_set[S::THUMB_MM] * 0.001f,
            g_set[S::PALM_MM] * 0.001f, g_set[S::FOREARM_MM] * 0.001f};
}
float bend_max(int f) { return f == FINGERS - 1 ? g_set[S::THUMB_BEND_MAX_DEG] : g_set[S::BEND_MAX_DEG]; }
Airs airs() {
    return {g_set[S::KNUCKLE_AIR_MM] * 0.001f, g_set[S::MIDDLE_AIR_MM] * 0.001f, g_set[S::TIP_AIR_MM] * 0.001f, g_set[S::THUMB_AIR_MM] * 0.001f,
            g_set[S::PALM_AIR_MM] * 0.001f, g_set[S::FOREARM_AIR_MM] * 0.001f};
}
float reach_m() { return g_set[S::REACH_CM] * 0.01f; }
// the bend's rule with the air of the pair a finger is nearest (fingermath.h Gaps::air: the larger of the two shapes')
BendRule rule(float air_m = -1.0f) { BendRule r = BEND; r.air_mm = air_m >= 0.0f ? air_m * 1000.0f : g_set[S::KNUCKLE_AIR_MM]; return r; }

// SHOW THE SHAPES (wall.txt's switch, the Collision tab): every finger joint and tip, the palm's and the forearm's middle,
// as spheres of the shape's own radius (pool.h FINGER_FIRST..). The places are this frame's drawn joints, so the pool
// puts them where the hand was one picture ago (as the bend itself, one frame late)
constexpr int SHOWN_PER_ARM = SHAPES;   // b264: one stretched ball a shape (was a ball a joint)
static_assert(2 * SHOWN_PER_ARM <= pool::FINGER_COUNT, "pool.h FINGER_COUNT is too small for the finger shapes");
// 2026-12-17 (b264, Tefa: "do the collision markers have to be round spheres, or can it be something that covers the
// surface?" -> stretched balls, "yes please that would be ideal!"): each of the 17 shapes an arm drawn as ONE ball
// stretched along its bone, the shape's own thickness, so the marker IS the tube the sums use
void draw(const Arm arm[2]) {
    int n = 0;
    for (int s = 0; s < 2; ++s)
        for (int k = 0; k < SHAPES; ++k, ++n) {
            if (k < PALM && arm[s].gone[k / BONES]) continue;   // a finger that is not there is not drawn
            const Tube& t = arm[s].shape[k];
            pool::tube(pool::FINGER_FIRST + n, Vec3{t.a.x, t.a.y, t.a.z}, Vec3{t.b.x, t.b.y, t.b.z}, t.r, pool::Colour::FINGER);
        }
}
FILE* g_trace = nullptr;
bool g_trace_tried = false;
int g_trace_lines = 0;                 // fingers that are not there (fingermath.h: GONE_M)
Call& joint_rotation() { static Call c("via.Joint", "get_Rotation", 0); return c; }

// ---- the two fingers Ethan loses (Tefa 2026-12-16: "on left hand Ethan has two last fingers bitten off but they still
// count as being there") ----
// The joints stay, full size (asked live at the Church save: scale 1, full lengths), so the bones cannot say it. The
// left hand is its own object under the player, pl1000HandL, whose mesh has parts: at the Church save part 0 is OFF and
// part 1 ON (parts 2 and 3 off). [measured 2026-12-16, simulator, n=1 save] Part 0 = the whole hand of the prologue is
// a [hypothesis] (no prologue save was looked at): while part 0 is off, the left ring and little finger are not there.
const char* const LEFT_HAND_OBJECT = "pl1000HandL";
constexpr int WHOLE_HAND_PART = 0;
constexpr int LOST_FINGERS[] = {2, 3};     // ring, little
constexpr float LOST_CHECK_S = 1.0f;
constexpr int MAX_CHILDREN = 64;
MO* g_left_hand_mesh = nullptr;
bool g_lost = false;
float g_lost_checked = -100.0f;
Call& get_child() { static Call c("via.Transform", "get_Child", 0); return c; }
Call& get_next() { static Call c("via.Transform", "get_Next", 0); return c; }
Call& get_game_object() { static Call c("via.Transform", "get_GameObject", 0); return c; }
Call& get_name() { static Call c("via.GameObject", "get_Name", 0); return c; }
Call& parts_enable() { static Call c("via.render.Mesh", "getPartsEnable", 1); return c; }

void check_lost(MO* transform) {
    const float now = now_s();
    if (now - g_lost_checked < LOST_CHECK_S) return;
    g_lost_checked = now;
    if (!is_managed(g_left_hand_mesh)) {
        g_left_hand_mesh = nullptr;
        MO* child = get_child().ptr(transform);
        for (int n = 0; child != nullptr && n < MAX_CHILDREN && g_left_hand_mesh == nullptr; ++n) {
            MO* go = get_game_object().ptr(child);
            if (go != nullptr && read_string(get_name().ptr(go)) == LEFT_HAND_OBJECT) g_left_hand_mesh = component(go, "via.render.Mesh");
            child = get_next().ptr(child);
        }
    }
    bool whole = true;
    const bool lost = g_left_hand_mesh != nullptr && parts_enable().value(g_left_hand_mesh, &whole, sizeof whole, {(void*)(uintptr_t)WHOLE_HAND_PART}) && !whole;
    if (lost != g_lost)
        LOGI("%s fingerwall: the left hand's ring and little finger %s", TAG, lost ? "are not there (the whole hand's mesh part is off): they touch nothing and nothing touches them" : "are there again");
    g_lost = lost;
}

Call& joint_position() { static Call c("via.Joint", "get_Position", 0); return c; }
bool at(MO* joint, V& out) {
    Vec3 p{};
    if (joint == nullptr || !joint_position().value(joint, &p, sizeof p) || !std::isfinite(p.x)) return false;
    out = {p.x, p.y, p.z};
    return true;
}

bool find(MO* transform) {
    if (g_found) return true;
    int missing = 0;
    for (int s = 0; s < 2; ++s) {
        for (int f = 0; f < FINGERS; ++f)
            for (int b = 0; b < BONES; ++b)
                if ((g_finger[s][f][b] = jointwriter::joint_by_name(transform, FINGER_JOINTS[s][f][b])) == nullptr) ++missing;
        if ((g_wrist[s] = jointwriter::joint_by_name(transform, WRIST[s])) == nullptr) ++missing;
        if ((g_elbow[s] = jointwriter::joint_by_name(transform, ELBOW[s])) == nullptr) ++missing;
    }
    if (missing != 0) {
        if (!g_missing_told) { g_missing_told = true; LOGI("%s fingerwall: %d joints are not there yet (the body is still loading, or this body has other names): nothing is measured until they are", TAG, missing); }
        return false;
    }
    LOGI("%s fingerwall: both hands' finger joints found: 17 shapes an arm, measuring only (stage 1)", TAG);
    return g_found = true;
}

bool arm_of(int s, Arm& out) {
    V finger[FINGERS][BONES], wrist{}, elbow{};
    for (int f = 0; f < FINGERS; ++f)
        for (int b = 0; b < BONES; ++b)
            if (!at(g_finger[s][f][b], finger[f][b])) return false;
    if (!at(g_wrist[s], wrist) || !at(g_elbow[s], elbow)) return false;
    out = build(finger, wrist, elbow, sizes(), airs());
    return true;
}
} // namespace

void pose() {
    if (!g_found || switches::off("fingerbend")) return;
    for (int s = 0; s < 2; ++s)
        for (int f = 0; f < FINGERS; ++f) {
            if (std::fabs(g_bend[s][f]) < BEND_ASK_MIN) continue;
            for (int b = 0; b < BONES; ++b) {
                const float half = g_bend[s][f] * BEND_SHARE[b] * 3.14159265f / 360.0f;
                jointwriter::ask_extra_turn(g_finger[s][f][b], Quat{0, 0, std::sin(half), std::cos(half)});
            }
        }
}

namespace {
// the finger's number for the next frame, from this frame's gap (fingerwall.h)
void bend_one(int s, int f, const Gaps& g, const Arm& me, const Arm& other) {
    float& bend = g_bend[s][f];
    if (g.with[f] < 0) { bend += bend > 0.0f ? -std::fmin(BEND.back_max, bend) : std::fmin(BEND.back_max, -bend); return; }   // a finger that is not there, or nothing to touch
    float lever = 0.0f, along = 0.0f;
    V knuckle{};
    Quat kq{};
    if (at(g_finger[s][f][0], knuckle) && joint_rotation().value(g_finger[s][f][0], &kq, sizeof kq) && std::isfinite(kq.w)) {
        const Vec3 axis = rotate(kq, Vec3{0, 0, 1});                     // the knuckle's bending line in the world
        const Knuckle k{knuckle, V{axis.x, axis.y, axis.z}};
        if (g.gap[f] < 0.0f) {                                           // inside: every shape it is inside has a say (fingermath.h)
            const Turn t = turn_of(me, other, f, k, rule().lever_min_m);
            lever = t.lever_m;
            along = t.along;                                             // +1: more bend is the way out; -1: less bend is
        } else lever = len(cross(k.axis, g.at[f] - knuckle));            // air: only how fast it may run back
    }
    g_along[s][f] = along;
    g_lever[s][f] = lever;
    bend = bend_next(bend, g.gap[f] * 1000.0f, lever, along, bend_max(f), rule(g.air[f]));
}

void trace() {
    if (switches::off("fingertrace") || g_trace_lines >= TRACE_MAX_LINES) return;
    bool worth = false;
    for (int s = 0; s < 2; ++s)
        for (int f = 0; f < FINGERS; ++f)
            if (g_gaps[s].with[f] >= 0 && (g_gaps[s].gap[f] * 1000.0f < TRACE_NEAR_MM || g_bend[s][f] != 0.0f)) worth = true;
    if (!worth) return;
    if (g_trace == nullptr) {
        if (g_trace_tried) return;
        g_trace_tried = true;
        g_trace = _wfsopen(paths::data(L"fingertrace.csv").c_str(), L"w", _SH_DENYNO);   // readable while the game runs
        if (g_trace == nullptr) return;
        std::fprintf(g_trace, "t");
        for (const char* side : {"L", "R"})
            for (int f = 0; f < FINGERS; ++f) std::fprintf(g_trace, ",%s%d_gap,%s%d_with,%s%d_bend,%s%d_along,%s%d_lever", side, f, side, f, side, f, side, f, side, f);
        std::fprintf(g_trace, "\n");
    }
    std::fprintf(g_trace, "%.4f", now_s());
    for (int s = 0; s < 2; ++s)
        for (int f = 0; f < FINGERS; ++f)
            std::fprintf(g_trace, ",%.2f,%d,%.2f,%.2f,%.1f", g_gaps[s].with[f] < 0 ? 999.0f : g_gaps[s].gap[f] * 1000.0f, g_gaps[s].with[f], g_bend[s][f], g_along[s][f], g_lever[s][f] * 1000.0f);
    std::fprintf(g_trace, "\n");
    if (++g_trace_lines % TRACE_FLUSH_LINES == 0) std::fflush(g_trace);
}
} // namespace

void after_flush() {
    g_have = false;
    const auto& player = ready::now();
    if (player.generation != g_generation) { g_generation = player.generation; g_found = false; g_missing_told = false; g_left_hand_mesh = nullptr; g_lost_checked = -100.0f; }
    read_settings();
    if (player.transform == nullptr || !player.hands_are_players || !find(player.transform)) return;
    Arm arm[2];
    if (!arm_of(0, arm[0]) || !arm_of(1, arm[1])) return;
    check_lost(player.transform);
    if (g_lost) for (int f : LOST_FINGERS) arm[0].gone[f] = true;
    if (g_set[S::SHOW] > 0.5f) draw(arm);   // 2026-12-17 (RE8-164 stage 2): drawn whether or not the hands are near; its own switch (b260)
    if (len(arm[0].shape[PALM].a - arm[1].shape[PALM].a) > reach_m()) {
        for (auto& side : g_inside) for (bool& in : side) in = false;
        for (auto& side : g_bend) for (float& b : side) b += b > 0.0f ? -std::fmin(BEND.back_max, b) : std::fmin(BEND.back_max, -b);   // hands apart: every finger runs back
        return;
    }
    g_gaps[0] = measure(arm[0], arm[1]);
    g_gaps[1] = measure(arm[1], arm[0]);
    g_have = true;
    for (int s = 0; s < 2; ++s) for (int f = 0; f < FINGERS; ++f) g_gone[s][f] = arm[s].gone[f];
    if (!switches::off("fingerbend"))
        for (int s = 0; s < 2; ++s)
            for (int f = 0; f < FINGERS; ++f) bend_one(s, f, g_gaps[s], arm[s], arm[1 - s]);
    trace();
    const float now = now_s();
    for (int s = 0; s < 2; ++s)
        for (int f = 0; f < FINGERS; ++f) {
            const bool in = g_gaps[s].gap[f] < 0.0f;
            if (in && !g_inside[s][f] && now - g_said_at[s][f] > SAY_AGAIN_S && g_lines++ < MAX_LINES) {
                g_said_at[s][f] = now;
                LOGI("%s fingerwall: the %s %s is %.1f mm inside the other arm's %s", TAG, s == 0 ? "left" : "right", FINGER_WORD[f],
                     -g_gaps[s].gap[f] * 1000.0f, SHAPE_WORD[g_gaps[s].with[f]]);
            }
            g_inside[s][f] = in;
        }
}

std::string state_json() {
    char text[760];
    if (!g_have) {
        std::snprintf(text, sizeof text, ",\"fingers\":{\"near\":false,\"l_bend\":[%.1f,%.1f,%.1f,%.1f,%.1f],\"r_bend\":[%.1f,%.1f,%.1f,%.1f,%.1f]}",
                      g_bend[0][0], g_bend[0][1], g_bend[0][2], g_bend[0][3], g_bend[0][4], g_bend[1][0], g_bend[1][1], g_bend[1][2], g_bend[1][3], g_bend[1][4]);
        return text;
    }
    Gaps l = g_gaps[0], r = g_gaps[1];
    for (int f = 0; f < FINGERS; ++f) { if (l.with[f] < 0) l.gap[f] = 0.999f; if (r.with[f] < 0) r.gap[f] = 0.999f; }   // a finger that is not there: 999 mm, not the sum's own huge number
    std::snprintf(text, sizeof text,
                  ",\"fingers\":{\"near\":true,\"l_mm\":[%.1f,%.1f,%.1f,%.1f,%.1f],\"l_with\":[%d,%d,%d,%d,%d],\"r_mm\":[%.1f,%.1f,%.1f,%.1f,%.1f],\"r_with\":[%d,%d,%d,%d,%d],"
                  "\"l_bend\":[%.1f,%.1f,%.1f,%.1f,%.1f],\"r_bend\":[%.1f,%.1f,%.1f,%.1f,%.1f],\"l_gone\":[%d,%d,%d,%d,%d],\"r_gone\":[%d,%d,%d,%d,%d]}",
                  l.gap[0] * 1000, l.gap[1] * 1000, l.gap[2] * 1000, l.gap[3] * 1000, l.gap[4] * 1000, l.with[0], l.with[1], l.with[2], l.with[3], l.with[4],
                  r.gap[0] * 1000, r.gap[1] * 1000, r.gap[2] * 1000, r.gap[3] * 1000, r.gap[4] * 1000, r.with[0], r.with[1], r.with[2], r.with[3], r.with[4],
                  g_bend[0][0], g_bend[0][1], g_bend[0][2], g_bend[0][3], g_bend[0][4], g_bend[1][0], g_bend[1][1], g_bend[1][2], g_bend[1][3], g_bend[1][4],
                  g_gone[0][0], g_gone[0][1], g_gone[0][2], g_gone[0][3], g_gone[0][4], g_gone[1][0], g_gone[1][1], g_gone[1][2], g_gone[1][3], g_gone[1][4]);
    return text;
}

} // namespace vr8::fingerwall
