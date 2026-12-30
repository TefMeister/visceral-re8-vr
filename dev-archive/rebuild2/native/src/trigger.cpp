// trigger.cpp -- see trigger.h
#include "trigger.h"

#include "base.h"
#include "bridge.h"
#include "gateload.h"
#include "gun.h"
#include "jointwriter.h"
#include "paths.h"
#include "sides.h"
#include "switches.h"

#include <cmath>
#include <cstdio>

namespace vr8::trigger {

namespace {
float g_set[4] = {22.0f, 35.0f, 0.07f, 0.10f};   // trigger deg, finger deg, pull s, release s (fallbacks; the finger + curls it, seen 2026-12-19)
float g_set_at = -100.0f;
float g_k = 0.0f, g_last = -1.0f;
float g_run = 0.0f;                                // 0..1 along the travel, eased into g_k
unsigned g_gun_gen = ~0u;
MO* g_trigger = nullptr;
bool g_held = false;

void read_settings() {
    const float now = now_s();
    if (now - g_set_at < 2.0f) return;
    g_set_at = now;
    FILE* f = _wfopen(paths::data(L"trigger.txt").c_str(), L"r");
    if (f == nullptr) return;
    float v[4];
    int n = 0;
    char line[200];
    while (n < 4 && std::fgets(line, sizeof line, f) != nullptr) {
        if (line[0] == '#') continue;
        char* p = line;
        while (n < 4) { char* e = nullptr; const float x = std::strtof(p, &e); if (e == p) break; v[n++] = x; p = e; }
    }
    std::fclose(f);
    if (n == 4) for (int i = 0; i < 4; ++i) g_set[i] = v[i];
}
} // namespace

void pose() {
    const auto& g = gun::now();
    if (switches::off("trigger") || g.transform == nullptr) { g_k = g_run = 0.0f; g_trigger = nullptr; return; }
    read_settings();
    if (g.generation != g_gun_gen) { g_gun_gen = g.generation; g_trigger = jointwriter::joint_by_name(g.transform, L"Trigger"); }
    const float now = now_s();
    const float dt = g_last < 0.0f ? 0.0f : std::fmin(0.1f, now - g_last);
    g_last = now;
    g_held = bridge::read(sides::gun_hand().trigger) > 0.5f && !gateload::active();   // 2026-12-25 (RE8-224): RT puts a round in then
    const float span = g_held ? g_set[2] : g_set[3];
    const float step = span > 0.005f ? dt / span : 1.0f;
    g_run = g_held ? std::fmin(1.0f, g_run + step) : std::fmax(0.0f, g_run - step);
    g_k = g_run * g_run * (3.0f - 2.0f * g_run);
    if (g_trigger != nullptr && g_k > 0.001f) {
        const float half = g_set[0] * g_k * 3.14159265f / 360.0f;
        jointwriter::ask_extra_turn(g_trigger, Quat{std::sin(half), 0, 0, std::cos(half)});
    }
}

float finger_deg() { return g_set[1] * g_k; }

std::string state_json() {
    char t[160];
    std::snprintf(t, sizeof t, ",\"trigger\":{\"held\":%s,\"k\":%.3f,\"joint\":%s,\"deg\":%.1f,\"finger\":%.1f}", g_held ? "true" : "false", g_k,
                  g_trigger ? "true" : "false", g_set[0] * g_k, g_set[1] * g_k);
    return t;
}

} // namespace vr8::trigger
