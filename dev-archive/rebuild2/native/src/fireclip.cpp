// fireclip.cpp -- see fireclip.h
#include "fireclip.h"

#include <cstdio>
#include <cstring>

#include "gun.h"
#include "puppet.h"
#include "ready.h"

namespace vr8::fireclip {

namespace {
// ---- the named numbers ------------------------------------------------------------------------------------------
constexpr float ARMED_GIVE_UP_S = 30.0f;   // armed this long with no shot: back to idle (the app can arm again)
constexpr int BODY_CATCH_FRAMES = 3;       // a body layer changing clip this many frames after the gun's still joins the hold
constexpr unsigned MAX_LAYERS = 16;        // body layers looked at (the player has 11 in Village)

enum class St { IDLE, ARMED, HELD };
const char* st_name(St s) { return s == St::IDLE ? "idle" : s == St::ARMED ? "armed" : "held"; }

struct LayerHold { bool held = false; float speed = 1.0f; float end = 0.0f; unsigned id = 0; };

St g_st = St::IDLE;
int g_seq_done = -1;
bool g_seq_known = false;
float g_armed_at = 0.0f;
unsigned g_gun_generation = 0, g_player_generation = 0;
MO* g_gun_motion = nullptr;
MO* g_body_motion = nullptr;
unsigned g_gun_id_before = 0;              // the gun layer's clip while armed (the idle one)
unsigned g_body_before[MAX_LAYERS]{};      // the body layers' clips the frame before the shot
unsigned g_body_count = 0;
LayerHold g_gun_hold;
LayerHold g_body_hold[MAX_LAYERS];
int g_frames_held = 0;
float g_frame = 0.0f;

Call& get_layer() { static Call c("via.motion.Motion", "getLayer", 1); return c; }
Call& layer_count() { static Call c("via.motion.Motion", "getLayerCount", 0); return c; }
Call& motion_id() { static Call c("via.motion.TreeLayer", "get_MotionID", 0); return c; }
Call& end_frame() { static Call c("via.motion.TreeLayer", "get_EndFrame", 0); return c; }
Call& get_speed() { static Call c("via.motion.TreeLayer", "get_Speed", 0); return c; }
Call& set_speed() { static Call c("via.motion.TreeLayer", "set_Speed", 1); return c; }
Call& set_frame() { static Call c("via.motion.TreeLayer", "set_Frame", 1); return c; }

MO* layer(MO* motion, unsigned i) {
    if (motion == nullptr || !is_managed(motion)) return nullptr;
    unsigned n = 0;
    if (!layer_count().value(motion, &n, sizeof n) || i >= n) return nullptr;   // never ask past the end
    return get_layer().ptr(motion, {(void*)(uintptr_t)i});
}
unsigned id_of(MO* l) { unsigned id = 0; return (l != nullptr && motion_id().value(l, &id, sizeof id)) ? id : 0; }
// a float result comes back as a DOUBLE in this loader (2026-12-09: get_EndFrame read 0 as a float, 42 through Lua; rec.cpp
// saw both kinds): the eight bytes are read, the float taken when it is a real number, else the double
float floatish(Call& c, MO* l, float dflt) {
    unsigned char bytes[8]{};
    if (l == nullptr || !c.value(l, bytes, sizeof bytes)) return dflt;
    float f = 0.0f;
    double d = 0.0;
    std::memcpy(&f, bytes, sizeof f);
    std::memcpy(&d, bytes, sizeof d);
    if (std::isfinite(f) && f != 0.0f && std::fabs(f) > 1.0e-6f && std::fabs(f) < 1.0e6f) return f;
    if (std::isfinite(d) && std::fabs(d) < 1.0e6) return (float)d;
    return dflt;
}
float end_of(MO* l) { return floatish(end_frame(), l, 0.0f); }
float speed_of(MO* l) { const float s = floatish(get_speed(), l, 1.0f); return s > 0.01f ? s : 1.0f; }   // never give back a stopped clip

void find_motions() {
    const auto& g = gun::now();
    if (g.generation != g_gun_generation) { g_gun_generation = g.generation; g_gun_motion = nullptr; }
    if (g_gun_motion == nullptr && g.object != nullptr) g_gun_motion = component(g.object, "via.motion.Motion");
    const auto& p = ready::now();
    if (p.generation != g_player_generation) { g_player_generation = p.generation; g_body_motion = nullptr; }
    if (g_body_motion == nullptr && p.player != nullptr) g_body_motion = component(p.player, "via.motion.Motion");
    g_body_count = 0;
    if (g_body_motion != nullptr && is_managed(g_body_motion)) {
        unsigned n = 0;
        if (layer_count().value(g_body_motion, &n, sizeof n)) g_body_count = n < MAX_LAYERS ? n : MAX_LAYERS;
    }
}

void hold_one(MO* l, LayerHold& h) {
    if (l == nullptr) return;
    float f = g_frame;
    if (h.end > 0.0f && f > h.end) f = h.end;
    set_speed().set_float(l, 0.0f);
    set_frame().set_float(l, f);
}

void give_back(const char* why) {
    if (g_gun_hold.held) {
        if (MO* l = layer(g_gun_motion, 0)) set_speed().set_float(l, g_gun_hold.speed);
    }
    for (unsigned i = 0; i < MAX_LAYERS; ++i) {
        if (!g_body_hold[i].held) continue;
        if (MO* l = layer(g_body_motion, i)) set_speed().set_float(l, g_body_hold[i].speed);
    }
    if (g_st == St::HELD) LOGI("%s fireclip: let go after %d frames held (%s)", TAG, g_frames_held, why);
    g_gun_hold = LayerHold{};
    for (auto& h : g_body_hold) h = LayerHold{};
    g_frames_held = 0;
}

void set_state(St s, const char* why) {
    if (s == g_st) return;
    if (g_st == St::HELD) give_back(why);
    LOGI("%s fireclip: %s -> %s (%s)", TAG, st_name(g_st), st_name(s), why);
    g_st = s;
}

void read_body_before() {
    for (unsigned i = 0; i < g_body_count; ++i) g_body_before[i] = id_of(layer(g_body_motion, i));
}

// body layers whose clip changed since the frame before the shot join the hold
int catch_body() {
    int added = 0;
    for (unsigned i = 0; i < g_body_count; ++i) {
        if (g_body_hold[i].held) continue;
        MO* l = layer(g_body_motion, i);
        const unsigned id = id_of(l);
        if (l == nullptr || id == 0 || id == g_body_before[i]) continue;
        g_body_hold[i] = {true, speed_of(l), end_of(l), id};
        ++added;
    }
    return added;
}

std::string body_list() {
    std::string s;
    char one[32];
    for (unsigned i = 0; i < MAX_LAYERS; ++i)
        if (g_body_hold[i].held) { std::snprintf(one, sizeof one, "%s%u:%u", s.empty() ? "" : " ", i, g_body_hold[i].id); s += one; }
    return s.empty() ? "none" : s;
}
} // namespace

void frame() {
    find_motions();
    const bool want = puppet::fire_on();
    const int seq = puppet::fire_seq();
    g_frame = puppet::fire_frame();
    if (g_frame < 0.0f) g_frame = 0.0f;
    const bool have_gun = g_gun_motion != nullptr && gun::now().transform != nullptr;

    if (!want || !have_gun) {
        g_seq_known = want;   // the app's arming number is taken as new only once it says "fire" again
        if (g_st != St::IDLE) set_state(St::IDLE, !want ? "the app let go" : "no gun in hand");
        g_seq_done = seq;
        return;
    }
    if (!g_seq_known) { g_seq_known = true; g_seq_done = seq - 1; }   // "fire" just came on: arm for this shot
    MO* gl = layer(g_gun_motion, 0);
    const unsigned gid = id_of(gl);
    if (seq != g_seq_done) {   // FIRE pressed (again): armed for the next shot
        g_seq_done = seq;
        if (g_st == St::HELD) give_back("FIRE pressed again");
        g_st = St::IDLE;
        set_state(St::ARMED, "FIRE: the next shot is held on its first frame");
        g_armed_at = now_s();
        g_gun_id_before = gid;
        read_body_before();
        return;
    }
    if (g_st == St::ARMED) {
        if (gl != nullptr && gid != 0 && gid != g_gun_id_before) {
            g_gun_hold = {true, speed_of(gl), end_of(gl), gid};
            catch_body();
            g_frames_held = 0;
            g_st = St::HELD;
            LOGI("%s fireclip: armed -> held: the gun's clip %u (was %u, %.0f frames), body layers %s, frame %.1f", TAG, gid,
                 g_gun_id_before, g_gun_hold.end, body_list().c_str(), g_frame);
        } else {
            g_gun_id_before = gid;   // idle clips may change while waiting; the shot is the change after this
            read_body_before();
            if (now_s() - g_armed_at > ARMED_GIVE_UP_S) set_state(St::IDLE, "no shot came while armed");
            return;
        }
    }
    if (g_st == St::HELD) {
        if (gid != g_gun_hold.id) { set_state(St::IDLE, "the game left the clip"); return; }
        if (g_frames_held < BODY_CATCH_FRAMES) {
            if (catch_body() > 0) LOGI("%s fireclip: body layers now %s", TAG, body_list().c_str());
        }
        ++g_frames_held;
        hold_one(gl, g_gun_hold);
        for (unsigned i = 0; i < MAX_LAYERS; ++i)
            if (g_body_hold[i].held) hold_one(layer(g_body_motion, i), g_body_hold[i]);
    }
}

std::string state_json() {
    char buf[256];
    std::snprintf(buf, sizeof buf, ",\"fire\":{\"state\":\"%s\",\"clip\":%u,\"frames\":%.1f,\"frame\":%.2f,\"body\":\"%s\"}", st_name(g_st),
                  g_gun_hold.id, g_gun_hold.end, g_frame, g_st == St::HELD ? body_list().c_str() : "");
    return buf;
}

} // namespace vr8::fireclip
