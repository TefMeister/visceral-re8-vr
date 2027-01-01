// trigger.cpp -- see trigger.h
#include "trigger.h"

#include "base.h"
#include "bridge.h"
#include "gateload.h"
#include "gun.h"
#include "jointwriter.h"
#include "paths.h"
#include "pullmath.h"
#include "pullread.h"
#include "sides.h"
#include "spare.h"
#include "switches.h"

#include <cmath>
#include <cstdio>

namespace vr8::trigger {

namespace {
float g_set[4] = {22.0f, 35.0f, 0.07f, 0.10f};   // trigger deg, finger deg, pull s, release s (fallbacks; the finger + curls it, seen 2026-12-19)
float g_set_at = -100.0f;
float g_last = -1.0f;
struct Pull {                                      // one gun's trigger: how far it is pulled, eased
    float run = 0.0f, k = 0.0f;                    // 0..1 along the travel, and the same eased
    unsigned generation = ~0u;
    MO* joint = nullptr;
    bool held = false;
    bool real = false;                             // k is the real trigger's own amount (RE8-210)
};
Pull g_gun, g_spare;                               // the gun that is worked on; the spare in the left hand beside it (2026-12-30, RE8-273)

void read_settings() {
    const float now = now_s();
    if (now - g_set_at < 2.0f) return;
    g_set_at = now;
    FILE* f = _wfopen(paths::data(L"trigger.txt").c_str(), L"r");
    if (f == nullptr) return;
    float v[6]{0, 0, 0, 0, pullmath::FIRES_AT, pullmath::LETS_GO_AT};
    int n = 0;
    char line[200];
    while (n < 6 && std::fgets(line, sizeof line, f) != nullptr) {
        if (line[0] == '#') continue;
        char* p = line;
        while (n < 6) { char* e = nullptr; const float x = std::strtof(p, &e); if (e == p) break; v[n++] = x; p = e; }
    }
    std::fclose(f);
    if (n >= 4) for (int i = 0; i < 4; ++i) g_set[i] = v[i];
    pullread::rule(v[4], v[5]);
}

// `hand` = whose trigger it is; `free` = that trigger is the gun's now (not loading a round, say)
void pull(Pull& p, MO* transform, unsigned generation, const sides::Side& side, bool free, float dt) {
    if (transform == nullptr) { p = Pull{}; return; }
    if (generation != p.generation) { p.generation = generation; p.joint = jointwriter::joint_by_name(transform, L"Trigger"); }
    const bool held = free && bridge::read(side.trigger) > 0.5f;
    p.held = held;
    p.real = free && pullread::live(side.hand);
    if (p.real) p.run = p.k = pullread::amount(side.hand);   // 2026-12-31 (RE8-210): where the real trigger is
    else {
        const float span = held ? g_set[2] : g_set[3];
        const float step = span > 0.005f ? dt / span : 1.0f;
        p.run = held ? std::fmin(1.0f, p.run + step) : std::fmax(0.0f, p.run - step);
        p.k = p.run * p.run * (3.0f - 2.0f * p.run);
    }
    if (p.joint != nullptr && p.k > 0.001f) {
        const float half = g_set[0] * p.k * 3.14159265f / 360.0f;
        jointwriter::ask_extra_turn(p.joint, Quat{std::sin(half), 0, 0, std::cos(half)});
    }
}
} // namespace

void pose() {
    const auto& g = gun::now();
    const auto& s = spare::now();
    const float now = now_s();
    static Step frame_step; const float frame_gap = frame_step.gap();   // RE8-320: the step in whole precision
    const float dt = g_last < 0.0f ? 0.0f : std::fmin(0.1f, frame_gap);
    g_last = now;
    const bool off = switches::off("trigger");
    if (!off) read_settings();
    pull(g_gun, off ? nullptr : g.transform, g.generation, sides::gun_hand(), !gateload::active(), dt);   // 2026-12-25 (RE8-224): RT puts a round in then
    pull(g_spare, off || !spare::beside() ? nullptr : s.transform, s.generation, sides::LEFT, true, dt);
}

float finger_deg(int hand) { return g_set[1] * (hand == sides::gun_hand().hand ? g_gun.k : g_spare.k); }

std::string state_json() {
    char t[240];
    std::snprintf(t, sizeof t, ",\"trigger\":{\"held\":%s,\"real\":%s,\"k\":%.3f,\"joint\":%s,\"deg\":%.1f,\"finger\":%.1f,\"spare_k\":%.3f}", g_gun.held ? "true" : "false", g_gun.real ? "true" : "false", g_gun.k,
                  g_gun.joint ? "true" : "false", g_set[0] * g_gun.k, g_set[1] * g_gun.k, g_spare.k);
    return t + pullread::state_json();
}

} // namespace vr8::trigger
