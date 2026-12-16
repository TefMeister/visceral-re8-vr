// fingerwall.cpp -- see fingerwall.h
#include "fingerwall.h"

#include "base.h"
#include "fingermath.h"
#include "jointwriter.h"
#include "ready.h"
#include "switches.h"

#include <cmath>
#include <cstdio>

namespace vr8::fingerwall {

namespace {
using namespace fingermath;
// the first sizes (metres): a grown man's hand; the Collision tab gets sliders for them in a later stage
constexpr Sizes SIZES{0.0100f, 0.0090f, 0.0080f, 0.0110f, 0.0300f, 0.0400f};
constexpr float REACH_M = 0.60f;           // hands further apart than this are not measured (nothing can touch)
constexpr float SAY_AGAIN_S = 1.0f;        // one log line per finger per touch, not one per frame
constexpr int MAX_LINES = 300;
// ---- the bend (stage 3) ----
constexpr float BEND_GAIN = 0.6f;          // degrees of bend per millimetre inside, a frame
constexpr float BEND_STEP_MAX = 5.0f;      // at most this many degrees a frame (a hand slapped in does not snap a finger)
constexpr float BEND_MAX = 50.0f;          // a finger gives way this far, then the rest is the hand's push (stage 4)
constexpr float BEND_AIR_MM = 2.0f;        // air a finger keeps before it starts to run back
constexpr float BEND_BACK_GAIN = 0.4f;     // degrees back per millimetre of air beyond that, a frame
constexpr float BEND_BACK_MAX = 3.0f;
constexpr float BEND_ACROSS = 0.25f;       // the way out is this much or less along the bend's own movement: not bent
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
Call& joint_rotation() { static Call c("via.Joint", "get_Rotation", 0); return c; }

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
    out = build(finger, wrist, elbow, SIZES);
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
void bend_one(int s, int f, const Gaps& g) {
    float& bend = g_bend[s][f];
    const float gap_mm = g.gap[f] * 1000.0f;
    if (gap_mm < 0.0f) {
        V knuckle{};
        Quat kq{};
        if (!at(g_finger[s][f][0], knuckle) || !joint_rotation().value(g_finger[s][f][0], &kq, sizeof kq) || !std::isfinite(kq.w)) return;
        const Vec3 axis = rotate(kq, Vec3{0, 0, 1});                     // the knuckle's bending line in the world
        const V arm = g.at[f] - knuckle;                                 // from the knuckle to the finger's touched point
        V move{axis.y * arm.z - axis.z * arm.y, axis.z * arm.x - axis.x * arm.z, axis.x * arm.y - axis.y * arm.x};   // where +bend carries it
        const float l = len(move);
        if (l < 1e-4f) return;
        const float along = dot(move * (1.0f / l), g.normal[f]);         // +1: more bend is the way out; -1: less bend is
        if (std::fabs(along) <= BEND_ACROSS) return;                     // hit from the side: the hand's push, not a bend
        const float step = std::fmin(BEND_STEP_MAX, -gap_mm * BEND_GAIN);
        bend += along > 0.0f ? step : -step;
    } else if (gap_mm > BEND_AIR_MM && bend != 0.0f) {
        const float back = std::fmin(std::fmin(BEND_BACK_MAX, (gap_mm - BEND_AIR_MM) * BEND_BACK_GAIN), std::fabs(bend));
        bend += bend > 0.0f ? -back : back;
    }
    bend = bend > BEND_MAX ? BEND_MAX : bend < -BEND_MAX ? -BEND_MAX : bend;
}
} // namespace

void after_flush() {
    g_have = false;
    const auto& player = ready::now();
    if (player.generation != g_generation) { g_generation = player.generation; g_found = false; g_missing_told = false; }
    if (player.transform == nullptr || !player.hands_are_players || !find(player.transform)) return;
    Arm arm[2];
    if (!arm_of(0, arm[0]) || !arm_of(1, arm[1])) return;
    if (len(arm[0].shape[PALM].a - arm[1].shape[PALM].a) > REACH_M) {
        for (auto& side : g_inside) for (bool& in : side) in = false;
        for (auto& side : g_bend) for (float& b : side) b += b > 0.0f ? -std::fmin(BEND_BACK_MAX, b) : std::fmin(BEND_BACK_MAX, -b);   // hands apart: every finger runs back
        return;
    }
    g_gaps[0] = measure(arm[0], arm[1]);
    g_gaps[1] = measure(arm[1], arm[0]);
    g_have = true;
    if (!switches::off("fingerbend"))
        for (int s = 0; s < 2; ++s)
            for (int f = 0; f < FINGERS; ++f) bend_one(s, f, g_gaps[s]);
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
    char text[600];
    if (!g_have) {
        std::snprintf(text, sizeof text, ",\"fingers\":{\"near\":false,\"l_bend\":[%.1f,%.1f,%.1f,%.1f,%.1f],\"r_bend\":[%.1f,%.1f,%.1f,%.1f,%.1f]}",
                      g_bend[0][0], g_bend[0][1], g_bend[0][2], g_bend[0][3], g_bend[0][4], g_bend[1][0], g_bend[1][1], g_bend[1][2], g_bend[1][3], g_bend[1][4]);
        return text;
    }
    const auto& l = g_gaps[0];
    const auto& r = g_gaps[1];
    std::snprintf(text, sizeof text,
                  ",\"fingers\":{\"near\":true,\"l_mm\":[%.1f,%.1f,%.1f,%.1f,%.1f],\"l_with\":[%d,%d,%d,%d,%d],\"r_mm\":[%.1f,%.1f,%.1f,%.1f,%.1f],\"r_with\":[%d,%d,%d,%d,%d],"
                  "\"l_bend\":[%.1f,%.1f,%.1f,%.1f,%.1f],\"r_bend\":[%.1f,%.1f,%.1f,%.1f,%.1f]}",
                  l.gap[0] * 1000, l.gap[1] * 1000, l.gap[2] * 1000, l.gap[3] * 1000, l.gap[4] * 1000, l.with[0], l.with[1], l.with[2], l.with[3], l.with[4],
                  r.gap[0] * 1000, r.gap[1] * 1000, r.gap[2] * 1000, r.gap[3] * 1000, r.gap[4] * 1000, r.with[0], r.with[1], r.with[2], r.with[3], r.with[4],
                  g_bend[0][0], g_bend[0][1], g_bend[0][2], g_bend[0][3], g_bend[0][4], g_bend[1][0], g_bend[1][1], g_bend[1][2], g_bend[1][3], g_bend[1][4]);
    return text;
}

} // namespace vr8::fingerwall
