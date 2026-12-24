// solids.cpp -- see solids.h.
#include "solids.h"

#include "json_mini.h"
#include "jointwriter.h"
#include "paths.h"
#include "pool.h"
#include "ready.h"
#include "switches.h"

#include <cmath>
#include <cstdio>
#include <filesystem>
#include <map>
#include <string>
#include <vector>

namespace vr8::solids {
namespace {
using namespace fingermath;
constexpr float CHECK_S = 0.05f, NEAR_M = 8.0f, LINE_R = 0.0007f, D2R = 3.14159265f / 180.0f;
const float DEFAULT_RGB[3] = {0.95f, 0.55f, 0.15f}, PICKED_RGB[3] = {1, 1, 1}, PALE_RGB[3] = {0.72f, 0.72f, 0.72f};

struct Node { V off{0, 0, 0}; float r = 0.004f; };
struct Shape {
    std::string name, on;
    V off{0, 0, 0}, world{0, 0, 0};
    float len = 0.0f, r = 0.03f, yaw = 0.0f, pitch = 0.0f;
    bool own = false;
    float rgb[3]{1, 1, 1};
    std::vector<Node> nodes;
};
std::vector<Shape> g_shapes;
std::map<std::string, MO*> g_joints;
unsigned g_generation = ~0u;
std::filesystem::file_time_type g_time{};
float g_checked = -1000.0f;
bool g_file_ok = false, g_show = true;
int g_sel = -1, g_node_sel = -1;
Tube g_tube[MAX];
int g_n = 0, g_world_near = 0;
bool g_sel_ok = false;
Vec3 g_sel_at{};
float g_last_push_mm[2] = {0, 0};
int g_push_i = 0;

Call& tf_pos() { static Call c("via.Transform", "get_Position", 0); return c; }
Call& jt_pos() { static Call c("via.Joint", "get_Position", 0); return c; }
Call& jt_rot() { static Call c("via.Joint", "get_Rotation", 0); return c; }
std::wstring wide(const std::string& s) { return std::wstring(s.begin(), s.end()); }

float num(const json::Value& o, const char* k, float fallback) {
    const json::Value* x = o.get(k);
    return x != nullptr && x->kind == json::Value::NUM && std::isfinite(x->n) ? (float)x->n : fallback;
}

void read_file() {
    const float now = now_s();
    if (now - g_checked < CHECK_S) return;
    g_checked = now;
    std::error_code ec;
    const auto path = paths::data(L"solids.json");
    const auto t = std::filesystem::last_write_time(path, ec);
    if (ec) { if (g_file_ok) { g_file_ok = false; g_shapes.clear(); LOGI("%s solids: solids.json is gone: no body or world shapes", TAG); } return; }
    if (g_file_ok && t == g_time) return;
    json::Value v;
    if (!json::load_file(path, v) || v.kind != json::Value::OBJ) return;   // caught mid-write: the next look gets it
    g_time = t;
    g_file_ok = true;
    g_shapes.clear();
    const json::Value* sel = v.get("sel");
    g_sel = sel != nullptr && sel->kind == json::Value::NUM ? (int)sel->n : -1;
    const json::Value* nsel = v.get("node");
    g_node_sel = nsel != nullptr && nsel->kind == json::Value::NUM ? (int)nsel->n : -1;
    const json::Value* show = v.get("show");
    g_show = show == nullptr || show->kind != json::Value::BOOL || show->b;
    int world = 0;
    if (const json::Value* list = v.get("spheres"); list != nullptr && list->kind == json::Value::ARR)
        for (const auto& z : list->arr) {
            if (z.kind != json::Value::OBJ) continue;
            Shape s;
            if (const json::Value* x = z.get("name"); x != nullptr && x->kind == json::Value::STR) s.name = x->s;
            if (const json::Value* x = z.get("on"); x != nullptr && x->kind == json::Value::STR) s.on = x->s;
            if (s.on == "world") ++world;
            s.off = {num(z, "x", 0.0f), num(z, "y", 0.0f), num(z, "z", 0.0f)};
            s.world = {num(z, "wx", 0.0f), num(z, "wy", 0.0f), num(z, "wz", 0.0f)};
            s.len = std::fmin(3.0f, std::fmax(0.0f, num(z, "len", 0.0f)));
            s.r = std::fmin(1.0f, std::fmax(0.002f, num(z, "r", 0.03f)));
            s.yaw = num(z, "yaw", 0.0f) * D2R;
            s.pitch = num(z, "pitch", 0.0f) * D2R;
            if (const json::Value* c = z.get("rgb"); c != nullptr && c->kind == json::Value::ARR && c->arr.size() >= 3) {
                s.own = true;
                for (int j = 0; j < 3; ++j) s.rgb[j] = c->arr[j].kind == json::Value::NUM ? (float)c->arr[j].n : 1.0f;
            }
            if (const json::Value* nl = z.get("nodes"); nl != nullptr && nl->kind == json::Value::ARR)
                for (const auto& n : nl->arr)
                    if (n.kind == json::Value::OBJ && s.nodes.size() < 12)
                        s.nodes.push_back({V{num(n, "x", 0.0f), num(n, "y", 0.0f), num(n, "z", 0.0f)}, std::fmin(0.5f, std::fmax(0.001f, num(n, "r", 0.004f)))});
            g_shapes.push_back(s);
        }
    LOGI("%s solids: solids.json read: %zu shapes (%d in the world, %zu on the body), picked %d, shown %s", TAG, g_shapes.size(), world,
         g_shapes.size() - world, g_sel, g_show ? "yes" : "no");
}
} // namespace

void place() {
    g_n = 0;
    g_push_i = 0;
    g_world_near = 0;
    g_sel_ok = false;
    read_file();
    if (g_shapes.empty()) g_last_push_mm[0] = g_last_push_mm[1] = 0.0f;   // the last push stayed on the readout (2026-12-25)
    const auto& player = ready::now();
    if (player.transform == nullptr || g_shapes.empty()) return;
    if (player.generation != g_generation) { g_generation = player.generation; g_joints.clear(); }
    Vec3 pp{};
    if (!tf_pos().value(player.transform, &pp, sizeof pp) || !std::isfinite(pp.x)) return;
    static Vec3 line_a[MAX], line_b[MAX];
    int lines = 0;
    for (int i = 0; i < (int)g_shapes.size() && g_n < MAX; ++i) {
        const Shape& s = g_shapes[i];
        Vec3 p{}, c{};
        Quat q{0, 0, 0, 1};
        if (s.on == "world") {
            c = Vec3{s.world.x + s.off.x, s.world.y + s.off.y, s.world.z + s.off.z};   // where it was made ("wx" "wy" "wz") + the sliders' x y z
            if (length(c - pp) > NEAR_M) continue;
            ++g_world_near;
        } else {
            auto it = g_joints.find(s.on);
            if (it == g_joints.end()) it = g_joints.emplace(s.on, jointwriter::joint_by_name(player.transform, wide(s.on).c_str())).first;
            MO* j = it->second;
            if (j == nullptr || !jt_pos().value(j, &p, sizeof p) || !jt_rot().value(j, &q, sizeof q) || !std::isfinite(p.x) || !std::isfinite(q.w)) continue;
            c = p + rotate(q, Vec3{s.off.x, s.off.y, s.off.z});
        }
        const float cy = std::cos(s.yaw), sy = std::sin(s.yaw), cp = std::cos(s.pitch), sp = std::sin(s.pitch);
        const Vec3 d = rotate(q, Vec3{sy * cp, sp, cy * cp});
        const float h = s.len * 0.5f;
        const Vec3 a{c.x - d.x * h, c.y - d.y * h, c.z - d.z * h}, b{c.x + d.x * h, c.y + d.y * h, c.z + d.z * h};
        g_tube[g_n] = {V{a.x, a.y, a.z}, V{b.x, b.y, b.z}, s.r, 0.0f};
        if (g_show) {
            pool::tube(pool::SOLID_FIRST + g_n, a, b, s.r, pool::Colour::WALL);
            const float* rgb = i != g_sel ? (s.own ? s.rgb : DEFAULT_RGB) : g_node_sel < 0 ? PICKED_RGB : PALE_RGB;
            pool::ball_rgb(pool::SOLID_FIRST + g_n, rgb[0], rgb[1], rgb[2]);
        }
        if (i == g_sel) { g_sel_ok = true; g_sel_at = c; }
        ++g_n;
        for (int n = 0; n < (int)s.nodes.size() && g_n < MAX; ++n) {
            const Vec3 nw = c + rotate(q, Vec3{s.nodes[n].off.x, s.nodes[n].off.y, s.nodes[n].off.z});
            g_tube[g_n] = {V{nw.x, nw.y, nw.z}, V{nw.x, nw.y, nw.z}, s.nodes[n].r, 0.0f};
            if (g_show) {
                pool::ball(pool::SOLID_FIRST + g_n, nw, s.nodes[n].r, pool::Colour::WALL);
                const float* rgb = i != g_sel ? (s.own ? s.rgb : DEFAULT_RGB) : (g_node_sel < 0 || n == g_node_sel) ? PICKED_RGB : PALE_RGB;
                pool::ball_rgb(pool::SOLID_FIRST + g_n, rgb[0], rgb[1], rgb[2]);
                if (lines < MAX) { line_a[lines] = nw; line_b[lines++] = c; }
            }
            ++g_n;
        }
    }
    for (int k = 0; k < lines; ++k) {   // the thin lines node-to-shape, in the last slots (drawn only)
        const int e = MAX - 1 - k;
        if (e < g_n) break;
        pool::tube(pool::SOLID_FIRST + e, line_a[k], line_b[k], LINE_R, pool::Colour::WALL);
        pool::ball_rgb(pool::SOLID_FIRST + e, 1.0f, 1.0f, 1.0f);
    }
}

// the deepest shape the ball is in decides (two shapes side by side never add up to a jump)
V push_out(V centre, float r) {
    V best{0, 0, 0};
    float deepest = 0.0f;
    for (int i = 0; i < g_n; ++i) {
        const Tube& t = g_tube[i];
        const V d = t.b - t.a;
        const float l2 = dot(d, d);
        float k = l2 > 1e-10f ? dot(centre - t.a, d) / l2 : 0.0f;
        k = k < 0.0f ? 0.0f : k > 1.0f ? 1.0f : k;
        const V out = centre - (t.a + d * k);
        const float dist = len(out), depth = r + t.r - dist;
        if (depth > deepest && dist > 1e-5f) { deepest = depth; best = out * (depth / dist); }
    }
    if (g_push_i < 2) g_last_push_mm[g_push_i++] = deepest * 1000.0f;
    return best;
}

std::string state_json() {
    char t[300];
    std::snprintf(t, sizeof t, ",\"solids\":{\"n\":%d,\"shapes\":%zu,\"world_near\":%d,\"sel\":%d,\"sel_ok\":%s,\"sel_at\":[%.4f,%.4f,%.4f],\"push_mm\":[%.1f,%.1f]}",
                  g_n, g_shapes.size(), g_world_near, g_sel, g_sel_ok ? "true" : "false", g_sel_at.x, g_sel_at.y, g_sel_at.z, g_last_push_mm[0], g_last_push_mm[1]);
    return t;
}
} // namespace vr8::solids
