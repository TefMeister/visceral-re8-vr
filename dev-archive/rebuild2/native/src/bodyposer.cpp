// bodyposer.cpp -- see bodyposer.h
#include "bodyposer.h"

#include "base.h"
#include "jointwriter.h"
#include "json_mini.h"
#include "leftgrip.h"
#include "paths.h"
#include "ready.h"

#include <algorithm>
#include <cmath>
#include <filesystem>
#include <string>

namespace vr8::bodyposer {

namespace {
// ---- the named numbers ------------------------------------------------------------------------------------------
constexpr float FILE_EVERY_S = 0.25f;      // body.json is looked at again this often
constexpr float PCT_MAX = 50.0f;           // every number is held to -50 .. 50 percent
constexpr float LOG_EVERY_S = 5.0f;        // the hands' distance to their targets, while a length is set
constexpr int TWISTS = 4;                  // twist joints looked for on a limb part (_Twist_0 .. _Twist_3; the legs have 3)

enum Part : int { SHOULDER, UPPER, FORE, HAND, THIGH, SHIN, PARTS };
const char* const PART_NAME[PARTS] = {"Shoulder", "UpperArm", "Forearm", "Hand", "Thigh", "Shin"};
const bool HAS_TWISTS[PARTS] = {false, true, true, false, true, true};
const bool TAKES_LENGTH[PARTS] = {true, true, true, false, false, false};
const bool TAKES_SIZE[PARTS] = {false, true, true, true, false, false};

struct Tune { float length = 0.0f, width = 0.0f, size = 0.0f; };
Tune g_tune[2][PARTS];                     // [0] left, [1] right
bool g_any_length = false;

// a joint whose place on its parent's bone this part sets: the game's own place kept, what was asked last remembered
struct Placed {
    MO* joint = nullptr;
    Vec3 rest{}, wrote{};
    bool have = false, written = false;
};
struct Scaled { MO* joint = nullptr; bool written = false; };
struct Side {
    bool looked = false;
    Placed upper;                          // the upper arm's own place: the shoulder's length
    Placed twist[PARTS][TWISTS];
    Scaled twist0[PARTS];                  // the first twist joint: the part's width
    Scaled hand, wep;
    MO* hand_joint = nullptr;
};
Side g_side[2];
unsigned g_generation = ~0u;
float g_file_at = -100.0f, g_log_at = -100.0f;
std::filesystem::file_time_type g_stamp{};
bool g_file_seen = false;

Call& joint_local_position() { static Call c("via.Joint", "get_LocalPosition", 0); return c; }
Call& joint_position() { static Call c("via.Joint", "get_Position", 0); return c; }
Call& tf_position() { static Call c("via.Transform", "get_Position", 0); return c; }

float pct(const json::Value* v) {
    if (v == nullptr || v->kind != json::Value::NUM || !std::isfinite(v->n)) return 0.0f;
    return std::clamp((float)v->n, -PCT_MAX, PCT_MAX);
}
float along(const Tune& t, Part p) { return (TAKES_LENGTH[p] ? 1.0f + t.length / 100.0f : 1.0f) * (TAKES_SIZE[p] && p != HAND ? 1.0f + t.size / 100.0f : 1.0f); }
float across(const Tune& t, Part p) { return (1.0f + t.width / 100.0f) * (TAKES_SIZE[p] ? 1.0f + t.size / 100.0f : 1.0f); }

void read_file() {
    const float now = now_s();
    if (now - g_file_at < FILE_EVERY_S) return;
    g_file_at = now;
    const std::wstring path = paths::data(L"body.json");
    std::error_code ec;
    const auto stamp = std::filesystem::last_write_time(path, ec);
    if (ec) {                                                   // no file: every part the game's own
        if (g_file_seen) { g_file_seen = false; for (auto& s : g_tune) for (auto& t : s) t = Tune{}; g_any_length = false; LOGI("%s bodyposer: body.json is gone: the body is the game's own", TAG); }
        return;
    }
    if (g_file_seen && stamp == g_stamp) return;
    json::Value v;
    if (!json::load_file(path, v)) return;                      // half written: the last good numbers stand, tried again
    g_stamp = stamp;
    g_file_seen = true;
    const json::Value* joints = v.get("joints");
    Tune fresh[2][PARTS];
    int set = 0;
    for (int s = 0; s < 2; ++s)
        for (int p = 0; p < PARTS; ++p) {
            const std::string name = std::string(s == 0 ? "L_" : "R_") + PART_NAME[p];
            const json::Value* j = joints != nullptr ? joints->get(name.c_str()) : nullptr;
            if (j == nullptr || j->kind != json::Value::OBJ) continue;
            Tune t;
            if (TAKES_LENGTH[p]) t.length = pct(j->get("length"));
            if (HAS_TWISTS[p]) t.width = pct(j->get("width"));
            if (TAKES_SIZE[p]) t.size = pct(j->get("size"));
            fresh[s][p] = t;
            if (t.length != 0.0f || t.width != 0.0f || t.size != 0.0f) {
                ++set;
                const Tune& o = g_tune[s][p];
                if (o.length != t.length || o.width != t.width || o.size != t.size)
                    LOGI("%s bodyposer: %s: length %+.0f %%, width %+.0f %%, size %+.0f %%", TAG, name.c_str(), t.length, t.width, t.size);
            }
        }
    g_any_length = false;
    for (int s = 0; s < 2; ++s)
        for (int p = 0; p < PARTS; ++p) {
            g_tune[s][p] = fresh[s][p];
            if (along(fresh[s][p], (Part)p) != 1.0f) g_any_length = true;
        }
    LOGI("%s bodyposer: body.json read: %d part(s) changed from the game's own", TAG, set);
}

std::wstring wide(const std::string& s) { return std::wstring(s.begin(), s.end()); }

void find(Side& side, int s, MO* tf) {
    side = Side{};
    side.looked = true;
    const std::string pre = s == 0 ? "L_" : "R_";
    side.upper.joint = jointwriter::joint_by_name(tf, wide(pre + "UpperArm").c_str());
    side.hand_joint = jointwriter::joint_by_name(tf, wide(pre + "Hand").c_str());
    side.hand.joint = side.hand_joint;
    side.wep.joint = jointwriter::joint_by_name(tf, wide(pre + "Wep").c_str());
    int twists = 0;
    for (int p = 0; p < PARTS; ++p) {
        if (!HAS_TWISTS[p]) continue;
        for (int k = 0; k < TWISTS; ++k) {
            side.twist[p][k].joint = jointwriter::joint_by_name(tf, wide(pre + PART_NAME[p] + "_Twist_" + std::to_string(k)).c_str());
            if (side.twist[p][k].joint != nullptr) ++twists;
        }
        side.twist0[p].joint = side.twist[p][0].joint;
    }
    LOGI("%s bodyposer: the %s side: upper arm %s, hand %s, weapon mount %s, %d twist joints", TAG, s == 0 ? "left" : "right",
         side.upper.joint ? "found" : "NOT found", side.hand_joint ? "found" : "NOT found", side.wep.joint ? "found" : "none", twists);
}

// a joint's place on its bone x f, asked before the solve; back at f = 1 the game's own is asked once more, then left alone
void place(Placed& j, float f, MO* ik) {
    if (j.joint == nullptr || (f == 1.0f && !j.written)) return;
    Vec3 p{};
    if (!joint_local_position().value(j.joint, &p, sizeof p) || !std::isfinite(p.x)) return;
    const bool ours = j.have && j.written && length(p - j.wrote) < 1e-5f;   // the game left our place there: the rest stands
    if (!ours) { j.rest = p; j.have = true; }
    j.wrote = Vec3{j.rest.x * f, j.rest.y * f, j.rest.z * f};
    jointwriter::ask_bone_place(jointwriter::Owner::BodyPoser, j.joint, j.wrote, ik);
    j.written = f != 1.0f;
}

void scale(Scaled& j, const Vec3& s) {
    const bool own = s.x == 1.0f && s.y == 1.0f && s.z == 1.0f;
    if (j.joint == nullptr || (own && !j.written)) return;
    jointwriter::ask_joint_scale(jointwriter::Owner::BodyPoser, j.joint, s);
    j.written = !own;
}
} // namespace

float bone_factor(bool left, int bone) {
    const Part p = bone == 0 ? UPPER : FORE;
    return along(g_tune[left ? 0 : 1][p], p);
}

void pose() {
    read_file();
    const auto& player = ready::now();
    if (player.generation != g_generation) { g_generation = player.generation; for (auto& s : g_side) s = Side{}; }
    if (player.transform == nullptr) return;
    leftgrip::find_hand_iks();
    const bool lengths = player.hands_are_players;
    for (int s = 0; s < 2; ++s) {
        Side& side = g_side[s];
        if (!side.looked) find(side, s, player.transform);
        const Tune* t = g_tune[s];
        MO* ik = s == 0 ? leftgrip::ik_left() : leftgrip::ik_right();
        place(side.upper, lengths ? along(t[SHOULDER], SHOULDER) : 1.0f, ik);
        for (int p = 0; p < PARTS; ++p) {
            if (!HAS_TWISTS[p]) continue;
            const float f = lengths ? along(t[p], (Part)p) : 1.0f;
            for (int k = 0; k < TWISTS; ++k) place(side.twist[p][k], f, nullptr);
            const float a = across(t[p], (Part)p);
            scale(side.twist0[p], Vec3{1.0f, a, a});            // the bones run along x [measured: every arm joint's place is on x]
        }
        const float h = 1.0f + t[HAND].size / 100.0f;
        scale(side.hand, Vec3{h, h, h});
        scale(side.wep, Vec3{1.0f / h, 1.0f / h, 1.0f / h});
    }
}

void after_flush() {
    const auto& player = ready::now();
    if (!g_any_length || player.transform == nullptr || !player.hands_are_players || now_s() - g_log_at < LOG_EVERY_S) return;
    g_log_at = now_s();
    float gap[2] = {-1.0f, -1.0f};
    for (int s = 0; s < 2; ++s) {
        MO* ik = s == 0 ? leftgrip::ik_left() : leftgrip::ik_right();
        MO* target = ik != nullptr ? field_obj(ik, "Target") : nullptr;
        Vec3 h{}, t{};
        if (g_side[s].hand_joint != nullptr && target != nullptr && joint_position().value(g_side[s].hand_joint, &h, sizeof h) &&
            tf_position().value(target, &t, sizeof t))
            gap[s] = length(h - t);
    }
    LOGI("%s bodyposer: with the body's own lengths the hands are %.4f m (left) and %.4f m (right) from their targets", TAG, gap[0], gap[1]);
}

} // namespace vr8::bodyposer
