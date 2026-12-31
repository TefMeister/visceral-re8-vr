// fingerwall.cpp -- see fingerwall.h
#include "fingerwall.h"

#include "base.h"
#include "fingermath.h"
#include "fingersettings.h"
#include "gunshapes.h"
#include "gun.h"
#include "breech.h"
#include "shells.h"
#include "trigger.h"
#include "bbutton.h"
#include "leftgrip.h"
#include "puppet.h"
#include "reload.h"
#include "json_mini.h"
#include "jointwriter.h"
#include "paths.h"
#include "pool.h"
#include "ready.h"
#include "sides.h"
#include "spreadmath.h"
#include "switches.h"
#include "wall.h"

#include <cmath>
#include <cstdio>
#include <filesystem>
#include <share.h>
#include <string>
#include <vector>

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
// RE8-199: a left finger further than this from the gun does not close onto it (it is not on the gun at all)
constexpr float WRAP_REACH_M = 0.04f;
bool g_wrap = false;                  // RE8-199: the left hand holds a gun part or a magazine this frame
Gaps g_gun_gaps{};                    // the left fingers to the gun's shapes alone (the way to close)
Gaps g_gun_gaps_r{};                  // RE8-208: the right fingers to the gun's shapes alone
bool g_right_gun = false;             // RE8-208: a gun in the right hand with shapes: its fingers stop on it
float g_toward[FINGERS]{};
// RE8-201 (Tefa 2026-12-19: "fingers open quickly but smoothly when letting go of the slide"): when the left hand stops
// holding, each left finger's bend goes back to its pose over RELEASE_S on an ease (fast at first, settling softly),
// instead of the even 2 degrees a frame the other bends run back by
constexpr float RELEASE_S = 0.25f;
bool g_wrap_was = false;
float g_release_at = -100.0f;
float g_release_from[FINGERS]{};
// true = the finger is in its release and `bend` was set for this frame
bool release_bend(int f, float& bend) {
    const float t = (now_s() - g_release_at) / RELEASE_S;
    if (t < 0.0f || t >= 1.0f) return false;
    const float k = 1.0f - (1.0f - t) * (1.0f - t) * (1.0f - t);   // ease out: quick at the start, soft at the end
    bend = g_release_from[f] * (1.0f - k);
    return true;
}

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
// 2026-12-31 (RE8-170, spreadmath.h): THE SPREAD: each finger's turn sideways, at its knuckle alone, plus = toward the little finger.
// The line it turns about is square to the bend's (the knuckle's own z) and to the bone: a fixed line in the knuckle's own axes, whose
// way round (which end is up) is settled once a body from where the little finger is
spreadmath::Hand g_spread[2];
V g_line[2][FINGERS]{};
float g_line_sign[2][FINGERS]{};            // 0 = not settled yet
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
float spread_max(int f) { return f == FINGERS - 1 ? std::fmin(g_set[S::SPREAD_MAX_DEG], g_set[S::THUMB_BEND_MAX_DEG]) : g_set[S::SPREAD_MAX_DEG]; }
float bend_max(int f) { return f == FINGERS - 1 ? g_set[S::THUMB_BEND_MAX_DEG] : g_set[S::BEND_MAX_DEG]; }
Airs airs() {
    return {g_set[S::KNUCKLE_AIR_MM] * 0.001f, g_set[S::MIDDLE_AIR_MM] * 0.001f, g_set[S::TIP_AIR_MM] * 0.001f, g_set[S::THUMB_AIR_MM] * 0.001f,
            g_set[S::PALM_AIR_MM] * 0.001f, g_set[S::FOREARM_AIR_MM] * 0.001f};
}
float reach_m() { return g_set[S::REACH_CM] * 0.01f; }
// the bend's rule with the air of the pair a finger is nearest (fingermath.h Gaps::air: the larger of the two shapes')
BendRule rule(float air_m = -1.0f) { BendRule r = BEND; r.air_mm = air_m >= 0.0f ? air_m * 1000.0f : g_set[S::KNUCKLE_AIR_MM]; return r; }

// SHOW THE SHAPES (wall.txt's switch, the Collision tab): every finger joint and tip, the palm's and the forearm's middle,
// as spheres of the shape's own radius (pool.h FINGER_FIRST..). The places are this frame's drawn joints; since
// 2026-12-20 (F-488) pool::pose_late() puts them there on the same frame (before: where the hand was one picture ago)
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
// ---- 2026-12-18 (RE8-179, Tefa: "can i spawn more of these balls, as many as i need"): THE ADDED ZONE SPHERES ----
// handzones.json (the app's Collision tab writes it): { "show": true, "sel": 0, "zones": [ { "arm": "L" | "R",
// "shape": 0..16 (the shape it rides: SHAPE_WORD's order), "x", "y", "z": metres from that shape's first joint in the
// joint's OWN axes, "len": metres along the shape's line (0 = a ball), "r": metres, "rgb": [r, g, b] (optional, 0..1) } ] }
// Each one is a shape of its arm (fingermath.h Arm::extra): the other hand's fingers bump into it as into the 17. It is
// drawn over everything as the 17 are, in the finger group's colour or its own; the one picked in the app ("sel")
// WHITE, so it can be found among the others. Read again within HZ_CHECK_S of a change (a drag in the app writes it).
constexpr float HZ_CHECK_S = 0.05f;
const float HZ_PICKED_RGB[3] = {1.0f, 1.0f, 1.0f};
// 2026-12-22 (RE8-219, the app's Spheres tab): a sphere's line may be TURNED on its bone ("yaw" / "pitch", degrees, about
// the bone joint's own y and x; 0 / 0 = along the bone, as before), and it may carry NODES: small spheres of their own at
// a place from its middle (the joint's own axes), which collide and are drawn with it, each with a thin line to its middle.
struct HzNode { V off{0, 0, 0}; float r = 0.004f; };
constexpr int HZ_NODES_MAX = 12;
constexpr float HZ_LINE_R = 0.0007f;        // the thin line from a node to its sphere
const float HZ_PALE_RGB[3] = {0.72f, 0.72f, 0.72f};   // the picked sphere while one of its nodes is the picked thing
struct HandZone { int side = 0; int shape = 0; V off{0, 0, 0}; float len = 0.0f, r = 0.01f; bool own = false; float rgb[3]{1, 1, 1};
                  float yaw = 0.0f, pitch = 0.0f; std::vector<HzNode> nodes; };
struct HzLine { Vec3 a, b; };
std::vector<HandZone> g_hz;
int g_hz_sel = -1, g_hz_node_sel = -1;
int g_hz_node[2][EXTRA_MAX];                // which node of its sphere an added shape is (-1 = the sphere itself)
std::vector<HzLine> g_hz_lines[2];          // drawn only (never measured): node to sphere
bool g_hz_show = false;
std::filesystem::file_time_type g_hz_time{};
float g_hz_checked = -1000.0f;
int g_hz_src[2][EXTRA_MAX];                 // which of g_hz each arm's added shape came from (for its colour)
bool g_hz_sel_ok = false;
Vec3 g_hz_sel_at{};
Quat g_hz_sel_q{0, 0, 0, 1};

void read_handzones() {
    const float now = now_s();
    if (now - g_hz_checked < HZ_CHECK_S) return;
    g_hz_checked = now;
    std::error_code ec;
    const auto path = paths::data(L"handzones.json");
    const auto t = std::filesystem::last_write_time(path, ec);
    if (ec) { if (!g_hz.empty()) { g_hz.clear(); g_hz_sel = -1; LOGI("%s fingerwall: handzones.json is gone: no added zone spheres", TAG); } return; }
    if (t == g_hz_time) return;
    json::Value v;
    if (!json::load_file(path, v) || v.kind != json::Value::OBJ) return;   // caught mid-write: the next look gets it
    g_hz_time = t;
    g_hz.clear();
    auto num = [](const json::Value* o, const char* k, float fallback) {
        const json::Value* x = o != nullptr ? o->get(k) : nullptr;
        return x != nullptr && x->kind == json::Value::NUM && std::isfinite(x->n) ? (float)x->n : fallback;
    };
    const json::Value* sel = v.get("sel");
    g_hz_sel = sel != nullptr && sel->kind == json::Value::NUM ? (int)sel->n : -1;
    const json::Value* nsel = v.get("node");
    g_hz_node_sel = nsel != nullptr && nsel->kind == json::Value::NUM ? (int)nsel->n : -1;
    const json::Value* show = v.get("show");
    g_hz_show = show != nullptr && show->kind == json::Value::BOOL && show->b;
    int per[2] = {0, 0};
    if (const json::Value* list = v.get("zones"); list != nullptr && list->kind == json::Value::ARR)
        for (const auto& z : list->arr) {
            if (z.kind != json::Value::OBJ) continue;
            HandZone h;
            const json::Value* arm = z.get("arm");
            h.side = arm != nullptr && arm->kind == json::Value::STR && (arm->s == "R" || arm->s == "r") ? 1 : 0;
            h.shape = (int)num(&z, "shape", 0.0f);
            if (h.shape < 0 || h.shape >= SHAPES) h.shape = 0;
            h.off = {num(&z, "x", 0.0f), num(&z, "y", 0.0f), num(&z, "z", 0.0f)};
            h.len = std::fmin(0.5f, std::fmax(0.0f, num(&z, "len", 0.0f)));
            h.r = std::fmin(0.2f, std::fmax(0.001f, num(&z, "r", 0.01f)));
            if (const json::Value* c = z.get("rgb"); c != nullptr && c->kind == json::Value::ARR && c->arr.size() >= 3) {
                h.own = true;
                for (int j = 0; j < 3; ++j) h.rgb[j] = c->arr[j].kind == json::Value::NUM ? (float)c->arr[j].n : 1.0f;
            }
            h.yaw = num(&z, "yaw", 0.0f) * 0.01745329f; h.pitch = num(&z, "pitch", 0.0f) * 0.01745329f;
            if (const json::Value* nl = z.get("nodes"); nl != nullptr && nl->kind == json::Value::ARR)
                for (const auto& n : nl->arr) {
                    if (n.kind != json::Value::OBJ || (int)h.nodes.size() >= HZ_NODES_MAX) continue;
                    h.nodes.push_back({V{num(&n, "x", 0.0f), num(&n, "y", 0.0f), num(&n, "z", 0.0f)}, std::fmin(0.1f, std::fmax(0.001f, num(&n, "r", 0.004f)))});
                }
            ++per[h.side];
            g_hz.push_back(h);
        }
    LOGI("%s fingerwall: handzones.json read: %zu added zone spheres (left hand %d, right hand %d; %d an arm at most), picked %d, shown %s", TAG,
         g_hz.size(), per[0], per[1], EXTRA_MAX, g_hz_sel, g_hz_show ? "yes" : "with SHOW THE SHAPES");
}

// the shape's first joint: a finger bone's own joint, the palm's wrist, the forearm's elbow
MO* joint_of_shape(int s, int k);

// every added zone sphere onto its arm, from the joints as drawn this frame
void add_handzones(Arm arm[2]) {
    arm[0].extras = arm[1].extras = 0;
    g_hz_lines[0].clear(); g_hz_lines[1].clear();
    g_hz_sel_ok = false;
    static Call rot("via.Joint", "get_Rotation", 0), pos("via.Joint", "get_Position", 0);
    for (int i = 0; i < (int)g_hz.size(); ++i) {
        const HandZone& h = g_hz[i];
        Arm& a = arm[h.side];
        if (a.extras >= EXTRA_MAX) continue;
        MO* j = joint_of_shape(h.side, h.shape);
        Vec3 p{};
        Quat q{};
        if (j == nullptr || !pos.value(j, &p, sizeof p) || !rot.value(j, &q, sizeof q) || !std::isfinite(p.x) || !std::isfinite(q.w)) continue;
        const Vec3 cw = p + rotate(q, Vec3{h.off.x, h.off.y, h.off.z});
        const V c{cw.x, cw.y, cw.z};
        const Tube& base = a.shape[h.shape];
        V dir = base.b - base.a;
        const float l = len(dir);
        dir = l > 1e-5f ? dir * (1.0f / l) : V{1, 0, 0};
        if (h.yaw != 0.0f || h.pitch != 0.0f) {   // 2026-12-29 (F-742): about two axes square to the line (it was the joint's own x: on a finger that IS the line, so TILT did nothing)
            const Vec3 d = rotate(conjugate(q), Vec3{dir.x, dir.y, dir.z});
            const V t = fingermath::aimed({d.x, d.y, d.z}, h.pitch, h.yaw);
            const Vec3 w = rotate(q, Vec3{t.x, t.y, t.z});
            dir = V{w.x, w.y, w.z};
        }
        g_hz_src[h.side][a.extras] = i;
        g_hz_node[h.side][a.extras] = -1;
        a.extra[a.extras++] = {c - dir * (h.len * 0.5f), c + dir * (h.len * 0.5f), h.r, base.air};
        for (int n = 0; n < (int)h.nodes.size() && a.extras < EXTRA_MAX; ++n) {
            const Vec3 nw = cw + rotate(q, Vec3{h.nodes[n].off.x, h.nodes[n].off.y, h.nodes[n].off.z});
            const V nv{nw.x, nw.y, nw.z};
            g_hz_src[h.side][a.extras] = i;
            g_hz_node[h.side][a.extras] = n;
            a.extra[a.extras++] = {nv, nv, h.nodes[n].r, base.air};
            g_hz_lines[h.side].push_back({nw, cw});
        }
        if (i == g_hz_sel) { g_hz_sel_ok = true; g_hz_sel_at = cw; g_hz_sel_q = q; }
    }
}

// RE8-179: the added zone spheres, each in the slots past the fixed ones (pool.h EXTRA_FIRST)
void draw_added(const Arm arm[2]) {
    for (int s = 0; s < 2; ++s)
        for (int e = 0; e < arm[s].extras && e < pool::EXTRA_PER_ARM; ++e) {
            const Tube& t = arm[s].extra[e];
            const int slot = pool::EXTRA_FIRST + s * pool::EXTRA_PER_ARM + e;
            pool::tube(slot, Vec3{t.a.x, t.a.y, t.a.z}, Vec3{t.b.x, t.b.y, t.b.z}, t.r, pool::Colour::FINGER);
            const int src = g_hz_src[s][e];
            const HandZone& h = g_hz[src];
            const int node = g_hz_node[s][e];
            const float* c = src != g_hz_sel ? (h.own ? h.rgb : nullptr)
                           : (g_hz_node_sel < 0 || node == g_hz_node_sel) ? HZ_PICKED_RGB : HZ_PALE_RGB;
            if (c != nullptr) pool::ball_rgb(slot, c[0], c[1], c[2]);
        }
    // the thin lines, in the arm's last slots (drawn only: a slot an added shape has is never taken)
    for (int s = 0; s < 2; ++s)
        for (int k = 0; k < (int)g_hz_lines[s].size(); ++k) {
            const int e = pool::EXTRA_PER_ARM - 1 - k;
            if (e < arm[s].extras) break;
            const int slot = pool::EXTRA_FIRST + s * pool::EXTRA_PER_ARM + e;
            pool::tube(slot, g_hz_lines[s][k].a, g_hz_lines[s][k].b, HZ_LINE_R, pool::Colour::FINGER);
            pool::ball_rgb(slot, 1.0f, 1.0f, 1.0f);
        }
}
static_assert(EXTRA_MAX <= pool::EXTRA_PER_ARM, "pool.h EXTRA_PER_ARM is smaller than an arm's added shapes");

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

MO* joint_of_shape(int s, int k) { return k < PALM ? g_finger[s][k / BONES][k % BONES] : k == PALM ? g_wrist[s] : g_elbow[s]; }

bool arm_of(int s, Arm& out) {
    V finger[FINGERS][BONES], wrist{}, elbow{};
    for (int f = 0; f < FINGERS; ++f)
        for (int b = 0; b < BONES; ++b)
            if (!at(g_finger[s][f][b], finger[f][b])) return false;
    if (!at(g_wrist[s], wrist) || !at(g_elbow[s], elbow)) return false;
    out = build(finger, wrist, elbow, sizes(), airs());
    return true;
}
Quat turn_about(V line, float deg) { const float h = deg * 3.14159265f / 360.0f, s = std::sin(h); return Quat{line.x * s, line.y * s, line.z * s, std::cos(h)}; }
Quat times(Quat a, Quat b) {
    return {a.w * b.x + a.x * b.w + a.y * b.z - a.z * b.y, a.w * b.y - a.x * b.z + a.y * b.w + a.z * b.x, a.w * b.z + a.x * b.y - a.y * b.x + a.z * b.w, a.w * b.w - a.x * b.x - a.y * b.y - a.z * b.z};
}
// a knuckle's bending line in the world: its own z, as it stood before the spread turned the joint about its other line
V bend_line(int s, int f, const Quat& kq) {
    const Vec3 a = rotate(times(kq, turn_about(g_line[s][f], -g_spread[s].s[f])), Vec3{0, 0, 1});
    return {a.x, a.y, a.z};
}
// each finger's spread line in the world, from the joints as drawn (and g_line, the same in the knuckle's own axes, for the next frame's turn)
bool spread_lines(int s, const Arm& me, spreadmath::Side& out) {
    const V palm = me.shape[PALM].b - me.shape[PALM].a, across = me.shape[3 * BONES].a - me.shape[0].a;   // wrist to the middle knuckle; index knuckle to little knuckle
    const float pl = len(palm), al = len(across);
    if (pl < 0.01f || al < 0.01f) return false;
    for (int f = 0; f < FINGERS; ++f) {
        Quat kq{};
        const V bone = me.shape[f * BONES].b - me.shape[f * BONES].a;
        const float bl = len(bone);
        out.line[f] = {me.shape[f * BONES].a, V{0, 0, 0}};
        out.straight[f] = f == FINGERS - 1 || bl < 1e-4f ? 1.0f : dot(bone, palm) / (bl * pl);
        if (me.gone[f] || bl < 1e-4f) continue;                      // a line of no length: nothing turns about it
        if (!joint_rotation().value(g_finger[s][f][0], &kq, sizeof kq) || !std::isfinite(kq.w)) return false;
        const Vec3 own = rotate(conjugate(kq), Vec3{bone.x / bl, bone.y / bl, bone.z / bl});
        V line = cross(V{0, 0, 1}, V{own.x, own.y, own.z});
        const float ll = len(line);
        if (ll < 0.2f) return false;                                // the bone lies along the bend's own line: not a finger we know
        line = line * (1.0f / ll);
        const Vec3 w = rotate(kq, Vec3{line.x, line.y, line.z});
        float& sign = g_line_sign[s][f];
        if (sign == 0.0f) {
            const float way = f == FINGERS - 1 ? 1.0f : dot(cross(V{w.x, w.y, w.z}, bone), across) / (bl * al);
            if (std::fabs(way) < 0.3f) return false;                // seen edge on (a fist): settled on a frame where it is plain
            sign = way > 0.0f ? 1.0f : -1.0f;
        }
        g_line[s][f] = line * sign;
        out.line[f].axis = V{w.x, w.y, w.z} * sign;
    }
    return true;
}
} // namespace

void pose() {
    if (!g_found || switches::off("fingerbend")) return;
    for (int s = 0; s < 2; ++s)
        for (int f = 0; f < FINGERS; ++f) {
            // RE8-209: the right index's trigger pull rides on its bend (jointwriter takes one extra turn a joint a frame)
            const float total = g_bend[s][f] + (f == 0 ? trigger::finger_deg(s) : 0.0f)
                              + (s == 1 && f == FINGERS - 1 ? bbutton::thumb_deg() : 0.0f);   // RE8-246 T1: the thumb's flick off B
            const float side = g_spread[s].s[f];                                  // RE8-170: the knuckle's turn sideways, on top of the bend
            const bool bent = std::fabs(total) >= BEND_ASK_MIN;
            if (!bent && std::fabs(side) < BEND_ASK_MIN) continue;
            for (int b = 0; b < BONES; ++b) {
                const Quat bend = turn_about(V{0, 0, 1}, bent ? total * BEND_SHARE[b] : 0.0f);
                if (b == 0) jointwriter::ask_extra_turn(g_finger[s][f][b], times(bend, turn_about(g_line[s][f], side)));
                else if (bent) jointwriter::ask_extra_turn(g_finger[s][f][b], bend);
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
        const Knuckle k{knuckle, bend_line(s, f, kq)};                   // the knuckle's bending line in the world
        if (g.gap[f] < 0.0f) {                                           // inside: every shape it is inside has a say (fingermath.h)
            const Turn t = turn_of(me, other, f, k, rule().lever_min_m);
            lever = t.lever_m;
            along = t.along;                                             // +1: more bend is the way out; -1: less bend is
        } else lever = len(cross(k.axis, g.at[f] - knuckle));            // air: only how fast it may run back
    }
    g_along[s][f] = along;
    g_lever[s][f] = lever;
    // 2026-12-19 (RE8-199): WRAP. The left hand holds the gun or a magazine: a finger with air between it and the gun closes
    // onto it (fingermath.h wrap_next) instead of running back to the pose; inside anything, the push out below answers
    // The finger's outer two bones decide here (g_gun_gaps): its knuckle bone resting on the gun is the palm on the metal,
    // not a finger inside it. Outer bones inside the gun: pushed out the way that leaves it; air: closed onto it.
    // 2026-12-19 (RE8-208, Tefa: "rework the right hand as well to not clip through the weapon at all"): the RIGHT hand on
    // its gun the same way: its fingers close onto the grip and stop on it; its index (the trigger finger) is only kept out
    // of the metal, never closed onto it
    const bool worker = s == sides::work_hand().hand;   // (g_gun_gaps, g_wrap: the hand that works on the gun; the ..._r: the one that holds it)
    const Gaps& gg = worker ? g_gun_gaps : g_gun_gaps_r;
    const bool gun_side = worker ? g_wrap : g_right_gun;
    const bool trigger_finger = s == 1 && f == 0;
    if (gun_side && gg.with[f] >= 0 && gg.gap[f] < WRAP_REACH_M && !(trigger_finger && gg.gap[f] >= 0.0f)) {
        const float gm = gg.gap[f] * 1000.0f;
        float tw = 0.0f, tl = 0.0f;
        V knuckle{};
        Quat kq{};
        if (at(g_finger[s][f][0], knuckle) && joint_rotation().value(g_finger[s][f][0], &kq, sizeof kq) && std::isfinite(kq.w)) {
            const Turn t = toward_of(Knuckle{knuckle, bend_line(s, f, kq)}, gg.at[f], gg.normal[f]);
            tw = t.along; tl = t.lever_m;
        }
        if (s == 0) g_toward[f] = tw;
        bend = gm < 0.0f ? bend_next(bend, gm, tl, -tw, bend_max(f), rule(gg.air[f]))
                         : wrap_next(bend, gm, tl, tw, bend_max(f), rule(gg.air[f]));
        return;
    }
    if (s == 0) g_toward[f] = 0.0f;
    if (s == sides::work_hand().hand && g.gap[f] >= 0.0f && release_bend(f, bend)) return;
    bend = bend_next(bend, g.gap[f] * 1000.0f, lever, along, bend_max(f), rule(g.air[f]));
}

void trace() {
    if (switches::off("fingertrace") || g_trace_lines >= TRACE_MAX_LINES) return;
    bool worth = false;
    for (int s = 0; s < 2; ++s)
        for (int f = 0; f < FINGERS; ++f)
            if (g_gaps[s].with[f] >= 0 && (g_gaps[s].gap[f] * 1000.0f < TRACE_NEAR_MM || g_bend[s][f] != 0.0f || g_spread[s].s[f] != 0.0f)) worth = true;
    if (!worth) return;
    if (g_trace == nullptr) {
        if (g_trace_tried) return;
        g_trace_tried = true;
        g_trace = _wfsopen(paths::data(L"fingertrace.csv").c_str(), L"w", _SH_DENYNO);   // readable while the game runs
        if (g_trace == nullptr) return;
        std::fprintf(g_trace, "t");
        for (const char* side : {"L", "R"})
            for (int f = 0; f < FINGERS; ++f) std::fprintf(g_trace, ",%s%d_gap,%s%d_with,%s%d_bend,%s%d_along,%s%d_lever", side, f, side, f, side, f, side, f, side, f);
        for (const char* side : {"L", "R"})                                       // RE8-170: behind the older columns
            for (int f = 0; f < FINGERS; ++f) std::fprintf(g_trace, ",%s%d_spread,%s%d_side", side, f, side, f);
        std::fprintf(g_trace, "\n");
    }
    std::fprintf(g_trace, "%.4f", now_s());
    for (int s = 0; s < 2; ++s)
        for (int f = 0; f < FINGERS; ++f)
            std::fprintf(g_trace, ",%.2f,%d,%.2f,%.2f,%.1f", g_gaps[s].with[f] < 0 ? 999.0f : g_gaps[s].gap[f] * 1000.0f, g_gaps[s].with[f], g_bend[s][f], g_along[s][f], g_lever[s][f] * 1000.0f);
    for (int s = 0; s < 2; ++s) for (int f = 0; f < FINGERS; ++f) std::fprintf(g_trace, ",%.2f,%.2f", g_spread[s].s[f], g_spread[s].along[f]);
    std::fprintf(g_trace, "\n");
    if (++g_trace_lines % TRACE_FLUSH_LINES == 0) std::fflush(g_trace);
}
} // namespace

namespace {
Arm g_arm[2]; bool g_arm_ok = false; int g_gun_shapes = 0;
}
const Arm* arms() { return g_arm_ok ? g_arm : nullptr; }

void after_flush() {
    g_have = false;
    g_arm_ok = false;
    const auto& player = ready::now();
    if (player.generation != g_generation) { g_generation = player.generation; g_found = false; g_missing_told = false; for (auto& hand : g_line_sign) for (float& sign : hand) sign = 0.0f; g_spread[0] = g_spread[1] = {}; g_left_hand_mesh = nullptr; g_lost_checked = -100.0f; }
    read_settings();
    read_handzones();
    if (player.transform == nullptr || !player.hands_are_players || !find(player.transform)) return;
    Arm arm[2];
    if (!arm_of(0, arm[0]) || !arm_of(1, arm[1])) return;
    check_lost(player.transform);
    if (g_lost) for (int f : LOST_FINGERS) arm[0].gone[f] = true;
    add_handzones(arm);
    g_arm[0] = arm[0]; g_arm[1] = arm[1]; g_arm_ok = true;   // RE8-198: the gun's shapes measure these too
    if (g_set[S::SHOW] > 0.5f) draw(arm);
    if (g_set[S::SHOW] > 0.5f || g_hz_show) draw_added(arm);   // 2026-12-17 (RE8-164 stage 2): drawn whether or not the hands are near; its own switch (b260)
    // 2026-12-19 (RE8-199): what the LEFT hand's fingers meet is the right arm AND the gun in it: the gun's shapes ride
    // on as more added shapes of the right arm, each keeping only the gun's own air (the finger rests on the metal)
    static Arm other_l;
    other_l = arm[1];
    g_gun_shapes = 0;
    if (g_set[S::GUN_FINGERS] > 0.5f && !switches::off("gunshapes")) {
        const Tube* gt = nullptr;
        const int n = gunshapes::tubes(gt);
        for (int i = 0; i < n && other_l.extras < EXTRA_MAX; ++i) {
            Tube t = gt[i];
            t.air = g_set[S::GUN_AIR_MM] * 0.001f;
            t.sole_air = true;
            other_l.extra[other_l.extras++] = t;
            ++g_gun_shapes;
        }
    }
    // RE8-207: a shell in the left hand is something its fingers close onto (and nothing the right hand meets)
    Tube shell{};
    const bool have_shell = (!switches::off("shells") && shells::tube(shell)) || breech::tube(shell);   // RE8-224: a round of a gun that opens
    if (have_shell) shell.air = g_set[S::GUN_AIR_MM] * 0.001f;
    static Tube gl[gunshapes::MAX + 1];
    int gn = 0;
    if (g_gun_shapes > 0) {
        const Tube* gt = nullptr;
        const int n = gunshapes::tubes(gt);
        for (int i = 0; i < n && gn < gunshapes::MAX; ++i) { gl[gn] = gt[i]; gl[gn].air = g_set[S::GUN_AIR_MM] * 0.001f; gl[gn].sole_air = true; ++gn; }
    }
    g_right_gun = gn > 0 && gun::now().transform != nullptr;
    if (g_right_gun) {
        const Arm* none = nullptr; (void)none;
        g_gun_gaps_r = measure_tubes(arm[sides::gun_hand().hand], gl, gn, 1);
    }
    if (have_shell) gl[gn++] = shell;
    // RE8-199: WRAP while the left hand holds a part of the gun (LG on a zone) or a magazine
    // (also while the app holds its puppet hand's LG: a hold being tuned closes the fingers; letting go of it releases them)
    g_wrap = gn > 0 && (leftgrip::docked() != leftgrip::Part::NONE || reload::well_dist() >= 0.0f || (puppet::on() && puppet::lg()) || have_shell);
    if (g_wrap) g_gun_gaps = measure_tubes(arm[sides::work_hand().hand], gl, gn, 1);   // the outer two bones: they close onto it
    if (g_wrap_was && !g_wrap) { g_release_at = now_s(); for (int f = 0; f < FINGERS; ++f) g_release_from[f] = g_bend[sides::work_hand().hand][f]; }
    if (g_wrap) g_release_at = -100.0f;
    g_wrap_was = g_wrap;
    // (the hands-apart check comes after the wrap decision since 2026-12-19, so a let-go far from the gun is seen too)
    if (len(arm[0].shape[PALM].a - arm[1].shape[PALM].a) > reach_m()) {
        for (auto& side : g_inside) for (bool& in : side) in = false;
        for (auto& hand : g_spread) hand.rest();
        for (int sd = 0; sd < 2; ++sd)
            for (int f = 0; f < FINGERS; ++f) {
                float& b = g_bend[sd][f];
                if (sd == sides::work_hand().hand && release_bend(f, b)) continue;   // RE8-201: a let-go left hand eases open
                b += b > 0.0f ? -std::fmin(BEND.back_max, b) : std::fmin(BEND.back_max, -b);   // hands apart: every finger runs back
            }
        return;
    }
    g_gaps[0] = measure(arm[0], other_l);
    static Arm other_r;
    other_r = arm[0];
    for (int i = 0; i < gn && other_r.extras < EXTRA_MAX; ++i) if (!(have_shell && i == gn - 1)) other_r.extra[other_r.extras++] = gl[i];
    g_gaps[1] = measure(arm[1], other_r);
    g_have = true;
    for (int s = 0; s < 2; ++s) for (int f = 0; f < FINGERS; ++f) g_gone[s][f] = arm[s].gone[f];
    if (!switches::off("fingerbend"))
        for (int s = 0; s < 2; ++s)
            for (int f = 0; f < FINGERS; ++f) bend_one(s, f, g_gaps[s], arm[s], s == 0 ? other_l : other_r);
    // RE8-170: sideways. Only the other arm's own shapes count, never the gun's; a hand that holds something keeps its fingers where they hold
    spreadmath::Hand next[2] = {g_spread[0], g_spread[1]};                   // both answer the hands as drawn
    for (int s = 0; s < 2; ++s) {
        const bool holds = s == sides::work_hand().hand ? g_wrap : g_right_gun;
        spreadmath::Side side{};
        if (holds || g_set[S::SPREAD_MAX_DEG] <= 0.0f || switches::off("fingerspread") || switches::off("fingerbend") || !spread_lines(s, arm[s], side)) next[s].rest();
        else next[s].step(arm[s], arm[1 - s], side, spread_max(0), spread_max(FINGERS - 1));
    }
    g_spread[0] = next[0]; g_spread[1] = next[1];
    trace();
    const float now = now_s();
    for (int s = 0; s < 2; ++s)
        for (int f = 0; f < FINGERS; ++f) {
            const bool in = g_gaps[s].gap[f] < 0.0f;
            if (in && !g_inside[s][f] && now - g_said_at[s][f] > SAY_AGAIN_S && g_lines++ < MAX_LINES) {
                g_said_at[s][f] = now;
                LOGI("%s fingerwall: the %s %s is %.1f mm inside the other arm's %s", TAG, s == 0 ? "left" : "right", FINGER_WORD[f],
                     -g_gaps[s].gap[f] * 1000.0f, g_gaps[s].with[f] < SHAPES ? SHAPE_WORD[g_gaps[s].with[f]] :
                     (s == 0 && g_gaps[s].with[f] >= SHAPES + arm[1].extras) ? "gun shape" : "added zone sphere");
            }
            g_inside[s][f] = in;
        }
}

std::string state_fingers();
std::string state_spread();   // RE8-170

namespace {
// RE8-179 / RE8-182: the added zone spheres for the app: how many, the picked one's middle and its joint's turn (the
// app turns a mouse drag in the world into the joint's own axes with it)
std::string handzones_json() {
    char t[300];
    std::snprintf(t, sizeof t, ",\"handzones\":{\"n\":%d,\"sel\":%d,\"sel_ok\":%s,\"sel_at\":[%.4f,%.4f,%.4f],\"sel_q\":[%.5f,%.5f,%.5f,%.5f]}",
                  (int)g_hz.size(), g_hz_sel, g_hz_sel_ok ? "true" : "false", g_hz_sel_at.x, g_hz_sel_at.y, g_hz_sel_at.z,
                  g_hz_sel_q.x, g_hz_sel_q.y, g_hz_sel_q.z, g_hz_sel_q.w);
    return t;
}
} // namespace

std::string state_json() {
    // RE8-199: whether the left hand wraps onto the gun now, each left finger's gap to the gun alone and its way toward it
    char t[300];
    Gaps g = g_gun_gaps;
    for (int f = 0; f < FINGERS; ++f) if (!g_wrap || g.with[f] < 0) g.gap[f] = 0.999f;
    std::snprintf(t, sizeof t, ",\"wrap\":{\"on\":%s,\"gun_mm\":[%.1f,%.1f,%.1f,%.1f,%.1f],\"toward\":[%.2f,%.2f,%.2f,%.2f,%.2f]}", g_wrap ? "true" : "false",
                  g.gap[0] * 1000, g.gap[1] * 1000, g.gap[2] * 1000, g.gap[3] * 1000, g.gap[4] * 1000, g_toward[0], g_toward[1], g_toward[2], g_toward[3], g_toward[4]);
    return state_fingers() + state_spread() + handzones_json() + t;
}

std::string state_spread() {
    char t[200];
    const auto& l = g_spread[0].s; const auto& r = g_spread[1].s;
    std::snprintf(t, sizeof t, ",\"l_spread\":[%.1f,%.1f,%.1f,%.1f,%.1f],\"r_spread\":[%.1f,%.1f,%.1f,%.1f,%.1f]", l[0], l[1], l[2], l[3], l[4], r[0], r[1], r[2], r[3], r[4]);
    return t;
}

std::string state_fingers() {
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
