// accuracy.cpp -- see accuracy.h
#define _CRT_SECURE_NO_WARNINGS   // plain C file calls, as the other settings readers
#include "accuracy.h"

#include "accuracymath.h"
#include "base.h"
#include "bridge.h"
#include "gun.h"
#include "leftgrip.h"
#include "paths.h"
#include "ready.h"
#include "reload.h"
#include "spare.h"
#include "switches.h"

#include <atomic>
#include <cmath>
#include <cstdio>
#include <cstring>

namespace vr8::accuracy {

namespace {
using namespace accuracymath;
constexpr float FILE_EVERY_S = 2.0f;
constexpr float SPEED_MAX_MPS = 12.0f;     // faster is a jump (a load, a cut), not a speed
constexpr int KEPT = 16;                   // shots remembered for the log
constexpr int MAX_LINES = 40;              // the first shots are all logged, then every 25th
constexpr float CHANGE_EVERY_S = 0.5f;

// ---- shared with the hooks (rule 8: plain numbers only) -----------------------------------------------------------------
std::atomic<void*> g_gun{nullptr};         // the gun core whose bullets are ours (nullptr = none: the game's own scatter)
std::atomic<float> g_cone{0.0f};           // radians, for a bullet fired now
std::atomic<float> g_pct{100.0f};
std::atomic<void*> g_spare{nullptr};       // 2026-12-30 (RE8-273): the spare in the left hand beside that gun: one hand, its own cone
std::atomic<float> g_spare_cone{0.0f}, g_spare_pct{100.0f};
struct Shot { float pct, cone, ours, games; };
Shot g_shot[KEPT];                         // written by the hook at g_shots % KEPT, read by frame() after g_shots moved
std::atomic<unsigned> g_shots{0}, g_refused{0};
thread_local bool t_have = false;          // createBullet's ray is kept for the createBulletImple that follows on this thread
thread_local void* t_this = nullptr;
thread_local V t_dir{};
thread_local unsigned t_rnd = 0;

// ---- main thread only ---------------------------------------------------------------------------------------------------
Settings g_set;
bool g_hook_tried = false, g_hooked = false;
float g_read_at = -100.0f, g_speed = 0.0f, g_changed_at = -100.0f;
int g_hold = -1, g_move = -1, g_lines = 0;
unsigned g_told = 0, g_told_refused = 0;

// a guarded copy: false when the memory could not be read or written (plain C inside: no objects to unwind)
bool guarded_copy(void* to, const void* from, size_t n) {
    __try { std::memcpy(to, from, n); return true; }
    __except (1) { return false; }
}

float rnd() {
    if (t_rnd == 0) t_rnd = 0x9E3779B9u ^ (unsigned)(uintptr_t)&t_rnd ^ (unsigned)(now_s() * 1000.0f);
    t_rnd ^= t_rnd << 13; t_rnd ^= t_rnd >> 17; t_rnd ^= t_rnd << 5;
    return (float)(t_rnd & 0xFFFFFF) / 16777216.0f;
}

int pre_create_bullet(int argc, void** argv, REFrameworkTypeDefinitionHandle*, unsigned long long) {
    t_have = false;
    if (argc < 3 || argv == nullptr || argv[1] == nullptr || argv[2] == nullptr || (argv[1] != g_gun.load(std::memory_order_relaxed) && argv[1] != g_spare.load(std::memory_order_relaxed))) return REFRAMEWORK_HOOK_CALL_ORIGINAL;
    float d[3];
    if (!guarded_copy(d, (const char*)argv[2] + 16, sizeof d)) return REFRAMEWORK_HOOK_CALL_ORIGINAL;
    const float l = std::sqrt(d[0] * d[0] + d[1] * d[1] + d[2] * d[2]);
    if (!(l > 0.5f && l < 1.5f)) return REFRAMEWORK_HOOK_CALL_ORIGINAL;   // not a direction: not the argument we take it for
    t_dir = V{d[0] / l, d[1] / l, d[2] / l};
    t_this = argv[1];
    t_have = true;
    return REFRAMEWORK_HOOK_CALL_ORIGINAL;
}

int pre_create_bullet_imple(int argc, void** argv, REFrameworkTypeDefinitionHandle*, unsigned long long) {
    if (!t_have || argc < 4 || argv == nullptr || argv[1] != t_this || argv[3] == nullptr) { t_have = false; return REFRAMEWORK_HOOK_CALL_ORIGINAL; }
    t_have = false;
    Q games{};
    Q clean{};
    const bool read = guarded_copy(&games, argv[3], sizeof games);
    const float n = read ? games.x * games.x + games.y * games.y + games.z * games.z + games.w * games.w : 0.0f;
    if (!read || !(n > 0.96f && n < 1.04f) || !clean_aim(t_dir, clean)) { g_refused.fetch_add(1, std::memory_order_relaxed); return REFRAMEWORK_HOOK_CALL_ORIGINAL; }
    const bool spare = t_this != g_gun.load(std::memory_order_relaxed);
    const float cone = (spare ? g_spare_cone : g_cone).load(std::memory_order_relaxed);
    const Q ours = scattered(clean, cone, rnd(), rnd());
    if (!guarded_copy(argv[3], &ours, sizeof ours)) { g_refused.fetch_add(1, std::memory_order_relaxed); return REFRAMEWORK_HOOK_CALL_ORIGINAL; }
    const unsigned i = g_shots.load(std::memory_order_relaxed);
    g_shot[i % KEPT] = Shot{(spare ? g_spare_pct : g_pct).load(std::memory_order_relaxed), cone, off_aim(ours, t_dir), off_aim(games, t_dir)};
    g_shots.store(i + 1, std::memory_order_release);
    return REFRAMEWORK_HOOK_CALL_ORIGINAL;
}
void post_nothing(void**, REFrameworkTypeDefinitionHandle, unsigned long long) {}

void read_file() {
    const float now = now_s();
    if (now - g_read_at < FILE_EVERY_S) return;
    g_read_at = now;
    Settings s;
    if (FILE* f = _wfopen(paths::data(L"accuracy.txt").c_str(), L"r"); f != nullptr) {
        float v[12];
        int n = 0;
        char line[200];
        while (n < 12 && std::fgets(line, sizeof line, f) != nullptr) {
            if (line[0] == '#') continue;
            char* p = line;
            while (n < 12) { char* end = nullptr; const float x = std::strtof(p, &end); if (end == p) break; v[n++] = x; p = end; }
        }
        std::fclose(f);
        if (n >= 9) for (int i = 0; i < 9; ++i) if (std::isfinite(v[i])) s.pct[i / 3][i % 3] = v[i];
        if (n >= 10 && v[9] >= 0.0f && v[9] <= 30.0f) s.cone_deg = v[9];
        if (n >= 12 && v[10] > 0.0f && v[11] > v[10]) { s.walk_mps = v[10]; s.run_mps = v[11]; }
    }
    if (std::memcmp(&s, &g_set, sizeof s) != 0)
        LOGI("%s accuracy: one hand %.0f / %.0f / %.0f %% (running / walking / still), a magazine in the hand %.0f / %.0f / %.0f, both hands %.0f / %.0f / %.0f; the cone %.1f deg at 0 %%; walking from %.2f m/s, running from %.2f", TAG,
             s.pct[0][0], s.pct[0][1], s.pct[0][2], s.pct[1][0], s.pct[1][1], s.pct[1][2], s.pct[2][0], s.pct[2][1], s.pct[2][2], s.cone_deg, s.walk_mps, s.run_mps);
    g_set = s;
}
const char* hold_name(int h) { return h == ONE ? "one hand" : h == MAG ? "the left hand on the gun with a magazine in it" : "both hands"; }
const char* move_name(int m) { return m == RUN ? "running" : m == WALK ? "walking" : "standing still"; }
} // namespace

void frame() {
    if (switches::off("accuracy")) { g_gun.store(nullptr, std::memory_order_relaxed); g_spare.store(nullptr, std::memory_order_relaxed); return; }
    if (!g_hook_tried) {
        g_hook_tried = true;
        auto* a = API::get()->tdb()->find_method("app.WeaponGunCore", "createBullet");
        auto* b = API::get()->tdb()->find_method("app.WeaponGunCore", "createBulletImple");
        if (a != nullptr && b != nullptr) { a->add_hook(pre_create_bullet, post_nothing, false); b->add_hook(pre_create_bullet_imple, post_nothing, false); g_hooked = true; }
        LOGI("%s accuracy: the game's bullet making (app.WeaponGunCore.createBullet %s, createBulletImple %s) is %s", TAG, a ? "found" : "NOT FOUND", b ? "found" : "NOT FOUND",
             g_hooked ? "watched: a handgun's bullets (the revolvers too) leave by the hold and the speed" : "left alone: the game's own scatter stays");
    }
    read_file();
    const auto& g = gun::now();
    const auto& pace = ready::pace();
    if (pace.ok && pace.speed_mps < SPEED_MAX_MPS) g_speed = eased_speed(g_speed, pace.speed_mps, pace.dt, g_set);
    const bool handgun = g_hooked && g.core != nullptr && g.kind != nullptr && ruled(g.kind->shape == gun::Shape::PISTOL, g.kind->reload == gun::Reload::MAG, g.kind->breech == gun::Breech::CYLINDER) && bridge::live() && ready::now().hands_are_players;
    if (!handgun) { g_gun.store(nullptr, std::memory_order_relaxed); g_hold = g_move = -1; }
    else {
        const int code = reload::state_code();
        const leftgrip::Part part = leftgrip::docked();
        const Hold hold = hold_class(steadies(part != leftgrip::Part::NONE, part == leftgrip::Part::SLIDE || part == leftgrip::Part::SLIDE_LEFT, leftgrip::grip_held()), code >= 10);
        const Move move = move_class(g_speed, g_set);
        const float pct = percent(hold, move, g_set);
        g_pct.store(pct, std::memory_order_relaxed);
        g_cone.store(cone_rad(pct, g_set), std::memory_order_relaxed);
        g_gun.store((void*)g.core, std::memory_order_relaxed);
        const float now = now_s();
        if ((hold != g_hold || move != g_move) && now - g_changed_at >= CHANGE_EVERY_S) {
            g_changed_at = now; g_hold = hold; g_move = move;
            if (g_lines < 400) { ++g_lines; LOGI("%s accuracy: the %s: %s, %s (%.2f m/s): %.0f %% (a cone of %.2f deg)", TAG, g.kind->name, hold_name(hold), move_name(move), g_speed, pct, cone_rad(pct, g_set) * 57.29578f); }
        }
    }
    if (!g_hooked || !spare::beside()) g_spare.store(nullptr, std::memory_order_relaxed);
    else {
        const float pct = percent(ONE, move_class(g_speed, g_set), g_set);
        g_spare_pct.store(pct, std::memory_order_relaxed);
        g_spare_cone.store(cone_rad(pct, g_set), std::memory_order_relaxed);
        g_spare.store((void*)spare::now().core, std::memory_order_relaxed);
    }
    // the shots the hook recorded since the last frame
    const unsigned shots = g_shots.load(std::memory_order_acquire);
    for (; g_told != shots; ++g_told) {
        if (shots - g_told > KEPT) { g_told = shots - KEPT; }
        if (g_told >= MAX_LINES && g_told % 25 != 0) continue;
        const Shot s = g_shot[g_told % KEPT];
        LOGI("%s accuracy: shot %u: %.0f %%, cone %.2f deg: this bullet %.2f deg off the aim (the game's own turn was %.2f deg off)", TAG, g_told + 1, s.pct, s.cone * 57.29578f, s.ours * 57.29578f, s.games * 57.29578f);
    }
    const unsigned refused = g_refused.load(std::memory_order_relaxed);
    if (refused != g_told_refused) { g_told_refused = refused; if (refused <= 10) LOGW("%s accuracy: a bullet was left as the game made it (its turn or its ray could not be read, or it pointed straight along -Z); %u so far", TAG, refused); }
}

std::string state_json() {
    char t[220];
    const unsigned shots = g_shots.load(std::memory_order_acquire);
    const Shot last = shots != 0 ? g_shot[(shots - 1) % KEPT] : Shot{};
    std::snprintf(t, sizeof t, ",\"accuracy\":{\"on\":%s,\"hold\":%d,\"move\":%d,\"speed\":%.2f,\"pct\":%.0f,\"cone_deg\":%.2f,\"shots\":%u,\"last_deg\":%.3f,\"last_games_deg\":%.3f,\"refused\":%u}",
                  g_gun.load(std::memory_order_relaxed) != nullptr ? "true" : "false", g_hold, g_move, g_speed, g_pct.load(std::memory_order_relaxed),
                  g_cone.load(std::memory_order_relaxed) * 57.29578f, shots, last.ours * 57.29578f, last.games * 57.29578f, g_refused.load(std::memory_order_relaxed));
    return t;
}

} // namespace vr8::accuracy
