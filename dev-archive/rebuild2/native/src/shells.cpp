// shells.cpp -- see shells.h
#include "shells.h"

#include "ammo.h"
#include "armstretch.h"
#include "bridge.h"
#include "gate.h"
#include "gun.h"
#include "gunsounds.h"
#include "jointwriter.h"
#include "leftgrip.h"
#include "paths.h"
#include "pool.h"
#include "ready.h"
#include "reload.h"
#include "switches.h"

#include <cmath>
#include <cstdio>
#include <string>

namespace vr8::shells {

namespace {
// shells.txt's numbers and their fallbacks: the hold (cm, degrees, the left hand joint's axes), the port's reach (cm), the
// slide's seconds and depth (cm). The hold's fallback is a first guess, tuned live with the numbers the state file gives.
// 2026-12-19 (Tefa: "the shell must actually slide in to the weapon and then dissapear, and the thumb has to travel behind
// the shell until it dissapears. thumb cannot clip into the gun"): a tenth number, how far into the port the HAND follows
// the shell (cm): the thumb behind the shell's base stops at the port's mouth while the shell goes on in and is gone
float g_set[10] = {0.0f, 0.0f, 1.3f, 0.0f, 0.0f, 0.0f, 5.0f, 0.45f, 6.5f, 3.0f};   // the hold: a shift off the thumb tip (cm)
constexpr int H_X = 0, H_RX = 3, PORT_CM = 6, SLIDE_S = 7, DEPTH_CM = 8, FOLLOW_CM = 9, N_SET = 10;
constexpr float RETURN_S = 0.15f;        // the hand back to the controller after the shell is in, on an ease
float g_set_at = -100.0f;
constexpr float SHELL_R_M = 0.0095f, SHELL_LEN_M = 0.065f;   // a 12-gauge shell: 19 mm across, 65 mm long
constexpr float POUCH_LEAVE_K = 1.2f;

enum class St { NONE, HAND, SLIDE };
St g_st = St::NONE;
bool g_lg_was = false, g_in_pouch = false;
float g_pouch_d = -1.0f;
float g_slide_t0 = 0.0f;
int g_pending = 0;                       // a round asked through the gate, not yet seen loaded
Vec3 g_from_p{}, g_shell_p{}, g_port_p{};
Quat g_from_q{0, 0, 0, 1}, g_shell_q{0, 0, 0, 1};
bool g_shell_ok = false;
// the hand riding the shell while it slides in (Owner::Reload outranks the grip and the wall)
bool g_hand_ok = false;
Vec3 g_hand0_p{}, g_last_p{};
Quat g_hand0_q{0, 0, 0, 1}, g_last_q{0, 0, 0, 1};
float g_return_t0 = -100.0f;
float g_port_d = -1.0f;
int g_taken = 0, g_in = 0;
unsigned g_gen = ~0u;
MO* g_lhand = nullptr;
// 2026-12-19 (Tefa: the shell "has to rotate naturally with the hand movement"): the shell is placed FROM THE FINGERS: its base
// on the thumb's tip, its nose toward the index and middle tips (the thumb behind it pushes it in); the hold's numbers in
// shells.txt are then a shift on top (cm, the shell's own axes) and a roll
MO* g_tip_j[3][2]{};                     // thumb, index, middle: their last two joints (F2/F3, Thumb2/Thumb3)
MO* g_bullet = nullptr;                  // the gun's own shell joint, at rest at the loading port
// 2026-12-22 (RE8-207, b308): the W870's shell joint rests INSIDE the magazine tube (0, 43, 280 mm in the gun's frame),
// where no hand gets; its loading gate's joint sits on the gun's underside (0, 29, 134 mm) [measured 2026-12-22,
// simulator, q_gunjoints.lua]. A gun that has this joint takes it as the port's PLACE; the turn and the way in stay
// the shell joint's. The M1897 has no such joint and keeps its shell joint (which rests at its receiver).
MO* g_gate = nullptr;
unsigned g_gun_gen = ~0u;

bool shotgun() {
    const auto& g = gun::now();
    return g.kind != nullptr && g.kind->reload == gun::Reload::ROUND && g.kind->pump && g.transform != nullptr;
}

void read_settings() {
    const float now = now_s();
    if (now - g_set_at < 2.0f) return;
    g_set_at = now;
    FILE* f = _wfopen(paths::data(L"shells.txt").c_str(), L"r");
    if (f == nullptr) return;
    float v[N_SET];
    int n = 0;
    char line[256];
    while (n < N_SET && std::fgets(line, sizeof line, f) != nullptr) {
        if (line[0] == '#') continue;
        char* p = line;
        while (n < N_SET) {
            char* end = nullptr;
            const float x = std::strtof(p, &end);
            if (end == p) break;
            v[n++] = x;
            p = end;
        }
    }
    std::fclose(f);
    if (n >= 9) {   // nine numbers (the first form) keep the follow's fallback
        bool changed = false;
        for (int i = 0; i < n; ++i) if (v[i] != g_set[i]) { g_set[i] = v[i]; changed = true; }
        if (changed) LOGI("%s shells: shells.txt: hold %.1f %.1f %.1f cm, turned %.0f %.0f %.0f deg; port %.1f cm, slide %.2f s, %.1f cm deep", TAG,
                          g_set[0], g_set[1], g_set[2], g_set[3], g_set[4], g_set[5], g_set[6], g_set[7], g_set[8]);
    }
}

Quat qmul(Quat a, Quat b) {
    return {a.w * b.x + a.x * b.w + a.y * b.z - a.z * b.y, a.w * b.y - a.x * b.z + a.y * b.w + a.z * b.x,
            a.w * b.z + a.x * b.y - a.y * b.x + a.z * b.w, a.w * b.w - a.x * b.x - a.y * b.y - a.z * b.z};
}
Quat from_deg(float rx, float ry, float rz) {   // x, then y, then z, each about the joint's own axis
    const float d = 3.14159265f / 360.0f;
    const Quat qx{std::sin(rx * d), 0, 0, std::cos(rx * d)}, qy{0, std::sin(ry * d), 0, std::cos(ry * d)}, qz{0, 0, std::sin(rz * d), std::cos(rz * d)};
    return qmul(qmul(qz, qy), qx);
}
Quat slerp(Quat a, Quat b, float t) {
    float d = a.x * b.x + a.y * b.y + a.z * b.z + a.w * b.w;
    if (d < 0.0f) { b = {-b.x, -b.y, -b.z, -b.w}; d = -d; }
    Quat r{a.x + (b.x - a.x) * t, a.y + (b.y - a.y) * t, a.z + (b.z - a.z) * t, a.w + (b.w - a.w) * t};
    const float n = std::sqrt(r.x * r.x + r.y * r.y + r.z * r.z + r.w * r.w);
    return {r.x / n, r.y / n, r.z / n, r.w / n};
}
Vec3 lerp(Vec3 a, Vec3 b, float t) { return {a.x + (b.x - a.x) * t, a.y + (b.y - a.y) * t, a.z + (b.z - a.z) * t}; }
float smooth(float t) { t = t < 0 ? 0 : t > 1 ? 1 : t; return t * t * (3 - 2 * t); }
Call& jpos() { static Call c("via.Joint", "get_Position", 0); return c; }
Call& jrot() { static Call c("via.Joint", "get_Rotation", 0); return c; }
bool joint_at(MO* j, Vec3& p, Quat& q) {
    return j != nullptr && jpos().value(j, &p, sizeof p) && jrot().value(j, &q, sizeof q) && std::isfinite(p.x) && std::isfinite(q.w);
}

void find_joints() {
    const auto& player = ready::now();
    if (player.generation != g_gen) { g_gen = player.generation; g_lhand = nullptr; g_pending = 0; }   // DC-010: a request dropped with the old player never counts down
    if (g_lhand == nullptr && player.transform != nullptr) {
        g_lhand = jointwriter::joint_by_name(player.transform, L"L_Hand");
        const wchar_t* const names[3][2] = {{L"L_Thumb2", L"L_Thumb3"}, {L"L_IndexF2", L"L_IndexF3"}, {L"L_MiddleF2", L"L_MiddleF3"}};
        for (int i = 0; i < 3; ++i) for (int k = 0; k < 2; ++k) g_tip_j[i][k] = jointwriter::joint_by_name(player.transform, names[i][k]);
    }
    const auto& g = gun::now();
    if (g.generation != g_gun_gen) { g_gun_gen = g.generation; g_bullet = nullptr; g_gate = g.transform ? jointwriter::joint_by_name(g.transform, L"LoadingGate_FK_0") : nullptr; if (g.transform) for (const wchar_t* n : gun::SHELL_JOINTS) if ((g_bullet = jointwriter::joint_by_name(g.transform, n)) != nullptr) break; }
}

void track_pouch() {
    Vec3 spot{};
    float r = 0.0f;
    g_pouch_d = -1.0f;
    if (bridge::flag(bridge::S_LEFT_ASLEEP) || !reload::pouch_spot(spot, r)) { g_in_pouch = false; return; }
    const Vec3 left{bridge::read_at(bridge::S_LEFT_AT, 0), bridge::read_at(bridge::S_LEFT_AT, 1), bridge::read_at(bridge::S_LEFT_AT, 2)};
    g_pouch_d = length(left - spot);
    if (!g_in_pouch && g_pouch_d < r) g_in_pouch = true;
    else if (g_in_pouch && g_pouch_d > r * POUCH_LEAVE_K) g_in_pouch = false;
}
} // namespace

void frame() {
    if (switches::off("shells") || !shotgun()) {
        if (g_st != St::NONE) LOGI("%s shells: no shotgun in hand any more: the shell goes back", TAG);
        g_st = St::NONE; g_in_pouch = false; g_lg_was = false;
        return;
    }
    read_settings();
    find_joints();
    const bool was_in = g_in_pouch;
    track_pouch();
    const bool lg = leftgrip::grip_held();
    const bool press = (lg && !g_lg_was) || (lg && g_in_pouch && !was_in);   // LG already held coming in counts (RE8-144's rule)
    g_lg_was = lg;
    if (g_st == St::NONE && press && g_in_pouch && leftgrip::docked() == leftgrip::Part::NONE && !ready::now().screen_open) {
        const int loaded = ammo::loaded(), cap = ammo::capacity(), carried = ammo::carried();
        if (carried == 0) LOGI("%s shells: LG at the pouch: no shells carried", TAG);
        else if (cap > 0 && loaded >= 0 && loaded + g_pending >= cap) LOGI("%s shells: LG at the pouch: the gun is full (%d of %d)", TAG, loaded, cap);
        else { g_st = St::HAND; ++g_taken; LOGI("%s shells: a shell is in the left hand (loaded %d of %d, carried %d)", TAG, loaded, cap, carried); }
    }
    if (g_st == St::HAND && !lg) { g_st = St::NONE; LOGI("%s shells: LG let go: the shell goes back to the pouch", TAG); }
    if (g_st == St::SLIDE && now_s() - g_slide_t0 >= g_set[SLIDE_S]) {
        g_st = St::NONE;
        ++g_pending;
        gate::ask(gate::Kind::Reload, []() {
            const int n = ammo::load_from_carried(1);
            ammo::tell_display();
            if (g_pending > 0) --g_pending;
            if (n > 0) ++g_in;
            bridge::pulse(0, 0.6f); bridge::pulse(1, 0.35f);   // RE8-221
            if (n > 0) gunsounds::say(gunsounds::Moment::ROUND_IN);   // RE8-226
            LOGI("%s shells: the shell is in: %s (loaded %d, carried %d)", TAG, n > 0 ? "one round added" : "NO round went in", ammo::loaded(), ammo::carried());
        });
    }
}

void pose() {
    g_shell_ok = false;
    g_port_d = -1.0f;
    if (switches::off("shells") || !shotgun()) return;
    pool::want_mag_copy();   // made in the background of play, ready before the first shell
    Vec3 bp{};
    Quat bq{};
    const bool port_ok = joint_at(g_bullet, bp, bq);
    if (port_ok && g_gate != nullptr) { Vec3 gp{}; Quat gq{}; if (joint_at(g_gate, gp, gq)) bp = gp; }   // the port on the gun's skin (see g_gate)
    if (port_ok) g_port_p = bp;
    if (g_st == St::HAND) {
        Vec3 tip[3];
        for (int i = 0; i < 3; ++i) {
            Vec3 a{}, b{};
            Quat q{};
            if (!joint_at(g_tip_j[i][0], a, q) || !joint_at(g_tip_j[i][1], b, q)) return;
            tip[i] = b + Vec3{(b.x - a.x) * 0.8f, (b.y - a.y) * 0.8f, (b.z - a.z) * 0.8f};   // the tip: the last bone carried on (fingermath TIP_K)
        }
        Vec3 hp{};
        Quat hq{};
        if (joint_at(g_lhand, hp, hq)) { const Vec3 s = armstretch::shift(true, hp); for (Vec3& t : tip) t = t + s; }   // the hand as the rubber arm will draw it
        const Vec3 nose{(tip[1].x + tip[2].x) * 0.5f, (tip[1].y + tip[2].y) * 0.5f, (tip[1].z + tip[2].z) * 0.5f};
        Vec3 ax = nose - tip[0];
        const float l = length(ax);
        if (!(l > 1e-4f)) return;
        ax = Vec3{ax.x / l, ax.y / l, ax.z / l};
        // the shortest turn taking the shell's own +z onto that line, then the hold's roll / turns
        Quat q{-ax.y, ax.x, 0.0f, 1.0f + ax.z};
        if (q.w < 1e-5f) q = Quat{1, 0, 0, 0};
        const float n = std::sqrt(q.x * q.x + q.y * q.y + q.z * q.z + q.w * q.w);
        q = Quat{q.x / n, q.y / n, q.z / n, q.w / n};
        g_shell_q = qmul(q, from_deg(g_set[H_RX], g_set[H_RX + 1], g_set[H_RX + 2]));
        g_shell_p = tip[0] + rotate(g_shell_q, Vec3{g_set[H_X] * 0.01f, g_set[H_X + 1] * 0.01f, g_set[H_X + 2] * 0.01f});
        g_shell_ok = true;
        if (port_ok) {
            const Vec3 mid = g_shell_p + rotate(g_shell_q, Vec3{0, 0, SHELL_LEN_M * 0.5f});
            g_port_d = length(mid - bp);
            if (g_port_d < g_set[PORT_CM] * 0.01f) {
                g_st = St::SLIDE; g_slide_t0 = now_s(); g_from_p = g_shell_p; g_from_q = g_shell_q;
                g_hand_ok = leftgrip::ik_target_left(g_hand0_p, g_hand0_q);
                LOGI("%s shells: the shell is at the port (%.1f cm): it slides in", TAG, g_port_d * 100.0f);
            }
        }
    }
    if (g_st == St::SLIDE && port_ok) {
        const float k = (now_s() - g_slide_t0) / (g_set[SLIDE_S] > 0.01f ? g_set[SLIDE_S] : 0.01f);
        const Vec3 along = rotate(bq, Vec3{0, 0, g_set[DEPTH_CM] * 0.01f});
        if (k < 0.6f) { const float t = smooth(k / 0.6f); g_shell_p = lerp(g_from_p, bp, t); g_shell_q = slerp(g_from_q, bq, t); }
        else { const float t = smooth((k - 0.6f) / 0.4f); g_shell_p = lerp(bp, bp + along, t); g_shell_q = bq; }
        g_shell_ok = true;
        if (g_hand_ok && leftgrip::ik_left() != nullptr) {
            // the shell as far as the hand follows it: all of the way onto the port, then FOLLOW cm of the DEPTH in
            Vec3 sp = g_shell_p;
            if (k >= 0.6f) {
                const float depth = g_set[DEPTH_CM] > 0.01f ? g_set[DEPTH_CM] : 0.01f;
                const float f = std::fmin(1.0f, g_set[FOLLOW_CM] / depth);
                const float t = std::fmin(smooth((k - 0.6f) / 0.4f), f);
                sp = lerp(bp, bp + along, t);
            }
            const Quat dq = qmul(g_shell_q, conjugate(g_from_q));
            g_last_p = sp + rotate(dq, g_hand0_p - g_from_p);
            g_last_q = qmul(dq, g_hand0_q);
            jointwriter::ask_hand_target(jointwriter::Owner::Reload, leftgrip::ik_left(), g_last_p, g_last_q);
            g_return_t0 = now_s() + g_set[SLIDE_S] * (1.0f - k);
        }
    }
    if (g_st != St::SLIDE && g_hand_ok) {   // the shell is in (or gone): the hand eases back to the controller
        const float r = (now_s() - g_return_t0) / RETURN_S;
        Vec3 cp{};
        Quat cq{};
        if (r >= 1.0f || !leftgrip::ik_target_left(cp, cq)) g_hand_ok = false;
        else if (r >= 0.0f) {
            const float t = smooth(r);
            jointwriter::ask_hand_target(jointwriter::Owner::Reload, leftgrip::ik_left(), lerp(g_last_p, cp, t), slerp(g_last_q, cq, t));
        } else jointwriter::ask_hand_target(jointwriter::Owner::Reload, leftgrip::ik_left(), g_last_p, g_last_q);
    }
    if (g_shell_ok) pool::mag_copy(g_shell_p, g_shell_q, 1);
}

bool in_hand() { return g_st != St::NONE; }
bool in_pouch() { return g_in_pouch && shotgun(); }

bool tube(fingermath::Tube& t) {
    if (g_st == St::NONE || !g_shell_ok) return false;
    const Vec3 a = g_shell_p, b = g_shell_p + rotate(g_shell_q, Vec3{0, 0, SHELL_LEN_M});
    t = {fingermath::V{a.x, a.y, a.z}, fingermath::V{b.x, b.y, b.z}, SHELL_R_M, 0.0f, true};
    return true;
}

std::string state_json() {
    char t[600];
    std::snprintf(t, sizeof t,
                  ",\"shells\":{\"st\":%d,\"in_pouch\":%s,\"pouch_d\":%.3f,\"port_d\":%.3f,\"shell_w\":[%.4f,%.4f,%.4f,%.5f,%.5f,%.5f,%.5f],\"port_w\":[%.4f,%.4f,%.4f],\"taken\":%d,\"in\":%d,\"loaded\":%d,\"carried\":%d}",
                  (int)g_st, g_in_pouch ? "true" : "false", g_pouch_d, g_port_d, g_shell_p.x, g_shell_p.y, g_shell_p.z, g_shell_q.x, g_shell_q.y,
                  g_shell_q.z, g_shell_q.w, g_port_p.x, g_port_p.y, g_port_p.z, g_taken, g_in, shotgun() ? ammo::loaded() : -1, shotgun() ? ammo::carried() : -1);
    return t;
}

} // namespace vr8::shells
