// gunshapes.cpp -- see gunshapes.h
#include "gunshapes.h"

#include "fingerwall.h"
#include "gun.h"
#include "json_mini.h"
#include "jointwriter.h"
#include "paths.h"
#include "pool.h"
#include "switches.h"

#include <cmath>
#include <cstdio>
#include <filesystem>
#include <map>
#include <string>
#include <vector>

namespace vr8::gunshapes {

namespace {
using namespace fingermath;

constexpr float CHECK_S = 0.05f;                       // the file looked at again
const float DEFAULT_RGB[3] = {0.10f, 0.85f, 0.90f};    // a gun shape with no colour of its own: cyan
const float PICKED_RGB[3] = {1.0f, 1.0f, 1.0f};
constexpr float GUN_AIR_M = 0.0f;                      // the gun keeps no air of its own; the finger's air counts
constexpr float SAY_AGAIN_S = 1.0f;
constexpr int MAX_LINES = 300;
// the joints a shape may ride, looked for once per gun (Village's names: headset log 2026-10-18, gun survey 2026-10-24;
// the rest are guesses that cost one look each). Only those found are offered by the app.
const wchar_t* const CANDIDATES[] = {L"Slide", L"Magazine", L"Magazine_second", L"Body", L"Trigger", L"Hammer", L"Barrel",
                                     L"Handle", L"Lever", L"Reload_Slider", L"Bolt", L"Cylinder", L"Grip", L"Muzzle", L"Root",
                                     L"root", L"Stock", L"Sight", L"Safety", L"Pump"};

struct Shape {
    std::string name, on;
    V off{0, 0, 0};
    float len = 0.0f, r = 0.01f, yaw = 0.0f, pitch = 0.0f;
    bool own = false;
    float rgb[3]{1, 1, 1};
    struct Node { V off{0, 0, 0}; float r = 0.004f; };
    std::vector<Node> nodes;   // 2026-12-22 (RE8-219): small spheres of their own from the shape's middle (its joint's axes), measured and drawn with it
};

json::Value g_file;
bool g_file_ok = false;
bool g_show = true;
int g_sel = -1;
std::filesystem::file_time_type g_time{};
float g_checked = -1000.0f;

unsigned g_gun_gen = ~0u;
std::string g_gun_id;
std::vector<Shape> g_shapes;                 // the gun in hand's, from the file
std::map<std::string, MO*> g_joints;         // the gun's joints found by name (nullptr = looked for, not there)
std::string g_found;                         // "Slide,Magazine" for the app
bool g_dirty = true;                         // the file or the gun changed: the list is cut again

Tube g_tube[MAX];
int g_n = 0;
int g_node_sel = -1;          // RE8-219: the picked node of the picked shape (-1 = the shape itself)
int g_tube_src[MAX]{};        // the shape each measured tube came from (a node's tube names its shape)
bool g_sel_ok = false;
Vec3 g_sel_at{};
Quat g_sel_q{0, 0, 0, 1};
Gaps g_gaps[2]{};
bool g_have_gaps = false;
// RE8-200 (2026-12-19): the left hand as drawn, in the GUN's own frame (mm): the wrist, then each finger's knuckle, middle
// joint, last joint and tip (index, middle, ring, little, thumb), for placing the hand on the gun by numbers
float g_lh[3 + FINGERS * 4 * 3]{};
bool g_lh_ok = false;
bool g_inside[2][FINGERS]{};
float g_said_at[2][FINGERS]{};
int g_lines = 0;

const char* const FINGER_WORD[FINGERS] = {"index finger", "middle finger", "ring finger", "little finger", "thumb"};

std::string narrow(const wchar_t* w) { std::string s; for (; *w; ++w) s += (char)*w; return s; }
std::wstring wide(const std::string& s) { return std::wstring(s.begin(), s.end()); }
std::string safe(const std::string& s) {   // for the state file: no quote, no backslash, no control character
    std::string o;
    for (char c : s) o += (c == '"' || c == '\\' || (unsigned char)c < 32) ? '_' : c;
    return o;
}

void read_file() {
    const float now = now_s();
    if (now - g_checked < CHECK_S) return;
    g_checked = now;
    std::error_code ec;
    const auto path = paths::data(L"gunshapes.json");
    const auto t = std::filesystem::last_write_time(path, ec);
    if (ec) { if (g_file_ok) { g_file_ok = false; g_dirty = true; LOGI("%s gunshapes: gunshapes.json is gone: no gun shapes", TAG); } return; }
    if (g_file_ok && t == g_time) return;
    json::Value v;
    if (!json::load_file(path, v) || v.kind != json::Value::OBJ) return;   // caught mid-write: the next look gets it
    g_time = t;
    g_file = v;
    g_file_ok = true;
    g_dirty = true;
    const json::Value* sel = v.get("sel");
    g_sel = sel != nullptr && sel->kind == json::Value::NUM ? (int)sel->n : -1;
    const json::Value* nsel = v.get("node");
    g_node_sel = nsel != nullptr && nsel->kind == json::Value::NUM ? (int)nsel->n : -1;
    const json::Value* show = v.get("show");
    g_show = show == nullptr || show->kind != json::Value::BOOL || show->b;
}

float num(const json::Value& o, const char* k, float fallback) {
    const json::Value* x = o.get(k);
    return x != nullptr && x->kind == json::Value::NUM && std::isfinite(x->n) ? (float)x->n : fallback;
}
std::string str(const json::Value& o, const char* k) {
    const json::Value* x = o.get(k);
    return x != nullptr && x->kind == json::Value::STR ? x->s : std::string();
}

// the gun in hand's list from the file; its joints looked for once per gun
void cut(const gun::Now& g) {
    if (g.generation != g_gun_gen) {
        g_gun_gen = g.generation;
        g_gun_id = g.kind != nullptr ? g.kind->id : g.id;
        g_joints.clear();
        g_found.clear();
        g_dirty = true;
        if (g.transform != nullptr)
            for (const wchar_t* n : CANDIDATES) {
                MO* j = jointwriter::joint_by_name(g.transform, n);
                g_joints[narrow(n)] = j;
                if (j != nullptr) g_found += (g_found.empty() ? "" : ",") + narrow(n);
            }
        if (g.transform != nullptr) LOGI("%s gunshapes: %s: joints a shape may ride: %s", TAG, g_gun_id.c_str(), g_found.empty() ? "none (the gun's own place only)" : g_found.c_str());
    }
    if (!g_dirty) return;
    g_dirty = false;
    g_shapes.clear();
    const json::Value* guns = g_file_ok ? g_file.get("guns") : nullptr;
    const json::Value* list = guns != nullptr ? guns->get(g_gun_id) : nullptr;
    if (list != nullptr && list->kind == json::Value::ARR)
        for (const auto& z : list->arr) {
            if (z.kind != json::Value::OBJ || (int)g_shapes.size() >= MAX) continue;
            Shape s;
            s.name = str(z, "name");
            s.on = str(z, "on");
            s.off = {num(z, "x", 0.0f), num(z, "y", 0.0f), num(z, "z", 0.0f)};
            s.len = std::fmin(0.6f, std::fmax(0.0f, num(z, "len", 0.0f)));
            s.r = std::fmin(0.1f, std::fmax(0.001f, num(z, "r", 0.01f)));
            s.yaw = num(z, "yaw", 0.0f);
            s.pitch = num(z, "pitch", 0.0f);
            if (const json::Value* c = z.get("rgb"); c != nullptr && c->kind == json::Value::ARR && c->arr.size() >= 3) {
                s.own = true;
                for (int j = 0; j < 3; ++j) s.rgb[j] = c->arr[j].kind == json::Value::NUM ? (float)c->arr[j].n : 1.0f;
            }
            if (const json::Value* nl = z.get("nodes"); nl != nullptr && nl->kind == json::Value::ARR)
                for (const auto& n : nl->arr)
                    if (n.kind == json::Value::OBJ && s.nodes.size() < 12)
                        s.nodes.push_back({V{num(n, "x", 0.0f), num(n, "y", 0.0f), num(n, "z", 0.0f)}, std::fmin(0.1f, std::fmax(0.001f, num(n, "r", 0.004f)))});
            g_shapes.push_back(s);
            if (!s.on.empty() && g_joints.find(s.on) == g_joints.end() && g.transform != nullptr) {
                MO* j = jointwriter::joint_by_name(g.transform, wide(s.on).c_str());   // a joint not on the candidates' list
                g_joints[s.on] = j;
                if (j != nullptr) g_found += (g_found.empty() ? "" : ",") + s.on;
            }
        }
    LOGI("%s gunshapes: %s: %zu shapes read, picked %d, shown %s", TAG, g_gun_id.c_str(), g_shapes.size(), g_sel, g_show ? "yes" : "no");
}

Call& tf_pos() { static Call c("via.Transform", "get_Position", 0); return c; }
Call& tf_rot() { static Call c("via.Transform", "get_Rotation", 0); return c; }
Call& jt_pos() { static Call c("via.Joint", "get_Position", 0); return c; }
Call& jt_rot() { static Call c("via.Joint", "get_Rotation", 0); return c; }

// the frame a shape rides: its joint's, else the gun's own
bool frame_of(const gun::Now& g, const std::string& on, Vec3& p, Quat& q) {
    if (!on.empty()) {
        auto it = g_joints.find(on);
        MO* j = it != g_joints.end() ? it->second : nullptr;
        if (j != nullptr && jt_pos().value(j, &p, sizeof p) && jt_rot().value(j, &q, sizeof q) && std::isfinite(p.x) && std::isfinite(q.w)) return true;
    }
    return g.transform != nullptr && tf_pos().value(g.transform, &p, sizeof p) && tf_rot().value(g.transform, &q, sizeof q) &&
           std::isfinite(p.x) && std::isfinite(q.w);
}
} // namespace

void place() {
    g_n = 0;
    g_sel_ok = false;
    g_have_gaps = false;
    if (switches::off("gunshapes")) return;
    read_file();
    const gun::Now& g = gun::now();
    if (g.transform == nullptr) { g_gun_gen = ~0u; return; }
    cut(g);
    constexpr float D2R = 3.14159265f / 180.0f;
    static Vec3 line_a[MAX], line_b[MAX];
    int lines = 0;
    for (int i = 0; i < (int)g_shapes.size() && g_n < MAX; ++i) {
        const Shape& s = g_shapes[i];
        Vec3 p{};
        Quat q{};
        if (!frame_of(g, s.on, p, q)) continue;
        const Vec3 c = p + rotate(q, Vec3{s.off.x, s.off.y, s.off.z});
        const float cy = std::cos(s.yaw * D2R), sy = std::sin(s.yaw * D2R), cp = std::cos(s.pitch * D2R), sp = std::sin(s.pitch * D2R);
        const Vec3 d = rotate(q, Vec3{sy * cp, sp, cy * cp});
        const float h = s.len * 0.5f;
        const Vec3 a{c.x - d.x * h, c.y - d.y * h, c.z - d.z * h}, b{c.x + d.x * h, c.y + d.y * h, c.z + d.z * h};
        g_tube[g_n] = {V{a.x, a.y, a.z}, V{b.x, b.y, b.z}, s.r, GUN_AIR_M};
        g_tube_src[g_n] = i;
        const float PALE[3] = {0.72f, 0.72f, 0.72f};
        if (g_show) {
            const int slot = pool::GUN_FIRST + g_n;
            pool::tube(slot, a, b, s.r, pool::Colour::WALL);
            const float* rgb = i != g_sel ? (s.own ? s.rgb : DEFAULT_RGB) : g_node_sel < 0 ? PICKED_RGB : PALE;
            pool::ball_rgb(slot, rgb[0], rgb[1], rgb[2]);
        }
        if (i == g_sel) { g_sel_ok = true; g_sel_at = c; g_sel_q = q; }
        ++g_n;
        for (int n = 0; n < (int)s.nodes.size() && g_n < MAX; ++n) {   // RE8-219: its nodes, each a ball of its own
            const Vec3 nw = c + rotate(q, Vec3{s.nodes[n].off.x, s.nodes[n].off.y, s.nodes[n].off.z});
            g_tube[g_n] = {V{nw.x, nw.y, nw.z}, V{nw.x, nw.y, nw.z}, s.nodes[n].r, GUN_AIR_M};
            g_tube_src[g_n] = i;
            if (g_show) {
                const int slot = pool::GUN_FIRST + g_n;
                pool::ball(slot, nw, s.nodes[n].r, pool::Colour::WALL);
                const float* rgb = i != g_sel ? (s.own ? s.rgb : DEFAULT_RGB) : (g_node_sel < 0 || n == g_node_sel) ? PICKED_RGB : PALE;
                pool::ball_rgb(slot, rgb[0], rgb[1], rgb[2]);
                if (lines < MAX) { line_a[lines] = nw; line_b[lines++] = c; }
            }
            ++g_n;
        }
    }
    for (int k = 0; k < lines; ++k) {   // the thin lines node-to-shape, in the last slots (drawn only, never measured)
        const int e = MAX - 1 - k;
        if (e < g_n) break;
        pool::tube(pool::GUN_FIRST + e, line_a[k], line_b[k], 0.0007f, pool::Colour::WALL);
        pool::ball_rgb(pool::GUN_FIRST + e, 1.0f, 1.0f, 1.0f);
    }
}

void after_flush() {
    g_have_gaps = false;
    if (switches::off("gunshapes")) return;
    const Arm* arm = fingerwall::arms();
    if (arm == nullptr || g_n == 0) return;
    for (int s = 0; s < 2; ++s) g_gaps[s] = measure_tubes(arm[s], g_tube, g_n);
    g_have_gaps = true;
    Vec3 gp{};
    Quat gq{};
    g_lh_ok = frame_of(gun::now(), "", gp, gq);
    if (g_lh_ok) {
        const Quat inv = conjugate(gq);
        auto put = [&](int at, V w) { const Vec3 l = rotate(inv, Vec3{w.x - gp.x, w.y - gp.y, w.z - gp.z}); g_lh[at] = l.x * 1000; g_lh[at + 1] = l.y * 1000; g_lh[at + 2] = l.z * 1000; };
        put(0, arm[0].shape[PALM].a);
        for (int f = 0; f < FINGERS; ++f) {
            put(3 + f * 12, arm[0].shape[f * BONES].a);
            put(3 + f * 12 + 3, arm[0].shape[f * BONES].b);
            put(3 + f * 12 + 6, arm[0].shape[f * BONES + 1].b);
            put(3 + f * 12 + 9, arm[0].shape[f * BONES + 2].b);
        }
    }
    const float now = now_s();
    for (int s = 0; s < 2; ++s)
        for (int f = 0; f < FINGERS; ++f) {
            const bool in = g_gaps[s].with[f] >= 0 && g_gaps[s].gap[f] < 0.0f;
            if (in && !g_inside[s][f] && now - g_said_at[s][f] > SAY_AGAIN_S && g_lines++ < MAX_LINES) {
                g_said_at[s][f] = now;
                const int w = g_gaps[s].with[f];
                LOGI("%s gunshapes: the %s %s is %.1f mm inside the gun's shape %d (%s)", TAG, s == 0 ? "left" : "right", FINGER_WORD[f],
                     -g_gaps[s].gap[f] * 1000.0f, w, w >= 0 && w < g_n && g_tube_src[w] < (int)g_shapes.size() ? g_shapes[g_tube_src[w]].name.c_str() : "?");
            }
            g_inside[s][f] = in;
        }
}

namespace {
float g_chk_err = 0.0f, g_chk_move = 0.0f, g_chk_at = -1000.0f;
int g_chk_frames = 0;
V g_chk_last{0, 0, 0};
bool g_chk_have_last = false;
}

void check_same_frame() {
    if (g_n == 0 || !g_show) { g_chk_have_last = false; return; }
    MO* t = pool::object_transform(pool::GUN_FIRST);
    Vec3 drawn{};
    if (t == nullptr || !tf_pos().value(t, &drawn, sizeof drawn) || !std::isfinite(drawn.x)) return;
    const V mid{(g_tube[0].a.x + g_tube[0].b.x) * 0.5f, (g_tube[0].a.y + g_tube[0].b.y) * 0.5f, (g_tube[0].a.z + g_tube[0].b.z) * 0.5f};
    const V e{drawn.x - mid.x, drawn.y - mid.y, drawn.z - mid.z};
    g_chk_err = std::fmax(g_chk_err, std::sqrt(e.x * e.x + e.y * e.y + e.z * e.z));
    if (g_chk_have_last) {
        const V m{mid.x - g_chk_last.x, mid.y - g_chk_last.y, mid.z - g_chk_last.z};
        g_chk_move = std::fmax(g_chk_move, std::sqrt(m.x * m.x + m.y * m.y + m.z * m.z));
    }
    g_chk_last = mid;
    g_chk_have_last = true;
    ++g_chk_frames;
    const float now = now_s();
    if (now - g_chk_at < 10.0f) return;
    if (g_lines++ < MAX_LINES)
        LOGI("%s gunshapes: same-frame check (F-488), %d frames: the first shape drawn up to %.2f mm from where the gun puts it; the gun moved up to %.1f mm a frame (the old lag)",
             TAG, g_chk_frames, g_chk_err * 1000.0f, g_chk_move * 1000.0f);
    g_chk_at = now;
    g_chk_err = g_chk_move = 0.0f;
    g_chk_frames = 0;
}

int tubes(const Tube*& out) { out = g_tube; return g_n; }

std::string state_json() {
    std::string o = ",\"gunshapes\":{\"gun\":\"" + safe(g_gun_id) + "\",\"n\":" + std::to_string(g_n) + ",\"sel\":" + std::to_string(g_sel) +
                    ",\"joints\":\"" + safe(g_found) + "\"";
    char t[600];
    std::snprintf(t, sizeof t, ",\"sel_ok\":%s,\"sel_at\":[%.4f,%.4f,%.4f],\"sel_q\":[%.5f,%.5f,%.5f,%.5f]", g_sel_ok ? "true" : "false",
                  g_sel_at.x, g_sel_at.y, g_sel_at.z, g_sel_q.x, g_sel_q.y, g_sel_q.z, g_sel_q.w);
    o += t;
    if (g_have_gaps) {
        Gaps l = g_gaps[0], r = g_gaps[1];
        for (int f = 0; f < FINGERS; ++f) { if (l.with[f] < 0) l.gap[f] = 0.999f; if (r.with[f] < 0) r.gap[f] = 0.999f; }
        std::snprintf(t, sizeof t, ",\"l_mm\":[%.1f,%.1f,%.1f,%.1f,%.1f],\"l_with\":[%d,%d,%d,%d,%d],\"r_mm\":[%.1f,%.1f,%.1f,%.1f,%.1f],\"r_with\":[%d,%d,%d,%d,%d]",
                      l.gap[0] * 1000, l.gap[1] * 1000, l.gap[2] * 1000, l.gap[3] * 1000, l.gap[4] * 1000, l.with[0], l.with[1], l.with[2], l.with[3], l.with[4],
                      r.gap[0] * 1000, r.gap[1] * 1000, r.gap[2] * 1000, r.gap[3] * 1000, r.gap[4] * 1000, r.with[0], r.with[1], r.with[2], r.with[3], r.with[4]);
        o += t;
    }
    if (g_lh_ok) {
        o += ",\"lh_gun\":[";
        for (int i = 0; i < 3 + FINGERS * 12; ++i) { std::snprintf(t, sizeof t, i ? ",%.1f" : "%.1f", g_lh[i]); o += t; }
        o += "]";
    }
    return o + "}";
}

} // namespace vr8::gunshapes
