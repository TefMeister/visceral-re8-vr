// fireclip.cpp -- see fireclip.h
#include "fireclip.h"

#include <cstdio>
#include <algorithm>
#include <cmath>
#include <cstring>
#include <set>

#include "bridge.h"
#include "gun.h"
#include "puppet.h"
#include "ready.h"

namespace vr8::fireclip {

namespace {
// ---- the named numbers ------------------------------------------------------------------------------------------
constexpr float ARMED_GIVE_UP_S = 30.0f;   // armed this long with no shot: back to idle (the app can arm again)
constexpr int BODY_CATCH_FRAMES = 3;       // a body layer changing clip this many frames after the gun's still joins the hold
constexpr unsigned MAX_LAYERS = 16;        // body layers looked at (the player has 11 in Village)
// PLAY SLOW (2026-12-11, step b, design 2026-12-09 section 4.3): the shot played with the whole game slowed, through the
// scene's own time scale (via.Scene get_TimeScale / set_TimeScale; b178's holster script read it the same way), so the
// muzzle flash, which runs on its own clock and cannot be held on a frame, is seen with the slide and the hands.
constexpr float SLOW_MIN = 0.05f;          // the slowest the app may ask (5 %)
constexpr float SLOW_GIVE_UP_S = 20.0f;    // a slow shot never runs longer than this (real seconds): the scale goes back

enum class St { IDLE, ARMED, HELD, SLOW };
const char* st_name(St s) { return s == St::IDLE ? "idle" : s == St::ARMED ? "armed" : s == St::HELD ? "held" : "slow"; }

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
float g_slow = 1.0f;                       // the time scale the slow shot runs at
float g_scale_before = 1.0f;               // the scene's own time scale, put back after
float g_slow_since = 0.0f;
unsigned g_slow_clip = 0;
// the gun's firing clip, for kick.h
constexpr float TRIGGER_S = 0.15f;         // a clip starting on the gun this soon after the trigger went down is its shot
constexpr float TRIGGER_DOWN = 0.5f;
constexpr float LOOP_BACK_FRAMES = 0.5f;   // the clip's frame this far back = it went round again (F-442)
// RE8-163 (2026-12-14, Tefa: PLAY SLOW "doesn't alway work, right now the last shot i did was just super quick" and it
// "shakes the gun for a few frames before the actual muzzle flash and gunshot, but doesn't include the recoil"): the LEMI
// has TWO firing clips (1 and 2, 42 frames) and a short clip 5 (10 frames) that can start before the shot; FIRE and PLAY
// SLOW took the first change after arming, so they sometimes caught clip 5 [log 2026-12-14 14:10:29: "clip 5 (10 frames)
// runs at 5 %", over 0.04 s later]. Now the shot's clips are a SET, learned from the trigger, and a clip shorter than
// SHOT_MIN_FRAMES is never taken for the shot while none is learned.
std::set<unsigned> g_shot_ids;
unsigned g_seen_gid = 0, g_shot_gun_generation = ~0u;
constexpr float SHOT_MIN_FRAMES = 20.0f;
bool is_shot_clip(unsigned id, float frames) {
    if (id == 0) return false;
    if (g_shot_ids.count(id)) return true;
    return frames >= SHOT_MIN_FRAMES && g_shot_ids.empty();
}
float g_last_slow_set = -1.0f;   // the scale this part last set (a "before" that reads this is ours, not the game's)
bool g_trigger_was = false, g_shot_now = false;
float g_trigger_at = -100.0f, g_shot_frame = 0.0f;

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

MO* scene_now() {
    static Call current("via.SceneManager", "get_CurrentScene", 0);
    return current.ptr(API::get()->get_native_singleton("via.SceneManager"));
}
Call& get_frame() { static Call c("via.motion.TreeLayer", "get_Frame", 0); return c; }
Call& scene_get_scale() { static Call c("via.Scene", "get_TimeScale", 0); return c; }
Call& scene_set_scale() { static Call c("via.Scene", "set_TimeScale", 1); return c; }
// the scene's time scale to `scale`; read back (measure, act, re-measure: the log says whether it took)
float time_scale(float scale) {
    MO* scene = scene_now();
    if (scene == nullptr) return -1.0f;
    g_last_slow_set = scale < 0.999f ? scale : -1.0f;
    scene_set_scale().set_float(scene, scale);
    return floatish(scene_get_scale(), scene, -1.0f);
}
void slow_end(const char* why) {
    const float back = time_scale(g_scale_before);
    LOGI("%s fireclip: slow shot over (%s): the time scale back to %.2f (reads %.2f)", TAG, why, g_scale_before, back);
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
    if (g_st == St::SLOW) slow_end(why);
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
    {   // which clip is this gun's shot, and is it on the gun now (kick.h)
        if (gun::now().generation != g_shot_gun_generation) { g_shot_gun_generation = gun::now().generation; g_shot_ids.clear(); g_seen_gid = 0; }
        const bool trigger = bridge::read(bridge::S_R_TRIGGER) > TRIGGER_DOWN;
        if (trigger && !g_trigger_was) g_trigger_at = now_s();
        g_trigger_was = trigger;
        MO* l0 = layer(g_gun_motion, 0);
        const unsigned id0 = id_of(l0);
        if (id0 != g_seen_gid) {
            if (g_seen_gid != 0 && id0 != 0 && now_s() - g_trigger_at < TRIGGER_S && !g_shot_ids.count(id0) && end_of(l0) >= SHOT_MIN_FRAMES) {
                g_shot_ids.insert(id0);
                LOGI("%s fireclip: this gun's firing clip is %u (it started with the trigger)", TAG, id0);
            }
            g_seen_gid = id0;
        }
        // F-442 (2026-12-14, Tefa: "both fire and play slow make the gun shake for some time after pressing the button ...
        // pressed RT in the Hand poser tab and the gun won't stop shaking"): the gun's firing clip stays on its layer and
        // plays round again with no trigger, and the kick replayed every round [measured 2026-12-14: the right hand swinging
        // ~±11 mm and ~±3 deg along the kick's one line with the robot still; kick.json all zero = still at once]. A round
        // of the clip is a shot only once: a clip that comes back to its start is a new shot only with a fresh trigger.
        static bool was_on = false, run = false;
        static float run_last = 0.0f;
        const bool on = l0 != nullptr && id0 != 0 && g_shot_ids.count(id0) > 0;
        if (!on) {
            run = false;
        } else {
            const float f = floatish(get_frame(), l0, 0.0f);
            const bool fresh = now_s() - g_trigger_at < TRIGGER_S;
            if (!was_on) run = true;                                   // the clip just came on
            else if (f + LOOP_BACK_FRAMES < run_last) run = fresh;     // round again: a shot only with a new trigger
            run_last = f;
            g_shot_frame = f;
        }
        was_on = on;
        g_shot_now = on && run;
    }
    const bool want = puppet::fire_on();
    const int seq = puppet::fire_seq();
    // 2026-12-17 (the EVP check-up, RE8-162): during PLAY SLOW the frame is the slowed clip's own, read further down. It
    // used to be overwritten here every tick with the app's slider frame (2 at rest) and read back from the clip only
    // later in the tick, so the shot's frame flickered 2 / 14 / 2 / 20 [measured 2026-12-17, evp_state at 1 Hz, 16 % and
    // 5 %] and whatever read it in between, the kick included, jumped to frame 2: the kick's peak.
    if (g_st != St::SLOW) {
        g_frame = puppet::fire_frame();
        if (g_frame < 0.0f) g_frame = 0.0f;
    }
    const float slow_pct = puppet::fire_slow();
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
        if (g_st == St::SLOW) slow_end("FIRE pressed again");   // RE8-163: the game's speed was left at the slow one
        g_st = St::IDLE;
        set_state(St::ARMED, "FIRE: the next shot is held on its first frame");
        g_armed_at = now_s();
        g_gun_id_before = gid;
        read_body_before();
        return;
    }
    if (g_st == St::ARMED) {
        const bool shot_clip = gl != nullptr && gid != g_gun_id_before && is_shot_clip(gid, end_of(gl));
        if (gl != nullptr && gid != 0 && gid != g_gun_id_before && !shot_clip) {   // a short clip before the shot: wait on
            LOGI("%s fireclip: armed: clip %u (%.0f frames) is not the shot, still waiting", TAG, gid, end_of(gl));
            g_gun_id_before = gid;
            return;
        }
        if (shot_clip && slow_pct > 0.0f && slow_pct < 100.0f) {
            // PLAY SLOW: the shot runs, the whole game slowed, until its clip ends
            g_slow = std::max(SLOW_MIN, slow_pct / 100.0f);
            g_scale_before = floatish(scene_get_scale(), scene_now(), 1.0f);
            if (!(g_scale_before > 0.01f) || std::fabs(g_scale_before - g_last_slow_set) < 0.001f) g_scale_before = 1.0f;
            const float now_scale = time_scale(g_slow);
            g_slow_since = now_s();
            g_slow_clip = gid;
            g_shot_ids.insert(gid);   // the kick rides the slowed shot too
            g_gun_hold = LayerHold{false, 1.0f, end_of(gl), gid};
            g_st = St::SLOW;
            g_frame = 0.0f;   // the slow shot's frame starts at the clip's start, not at the app's slider frame
            LOGI("%s fireclip: armed -> slow: the gun's clip %u (%.0f frames) runs at %.0f %% (the time scale was %.2f, now reads %.2f)", TAG,
                 gid, g_gun_hold.end, g_slow * 100.0f, g_scale_before, now_scale);
            return;
        }
        if (shot_clip) {
            g_gun_hold = {true, speed_of(gl), end_of(gl), gid};
            g_shot_ids.insert(gid);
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
    if (g_st == St::SLOW) {
        if (gid != g_slow_clip) { set_state(St::IDLE, "the shot's clip ended"); return; }
        if (now_s() - g_slow_since > SLOW_GIVE_UP_S) { set_state(St::IDLE, "the slow shot ran too long"); return; }
        const float s = floatish(scene_get_scale(), scene_now(), g_slow);
        if (std::fabs(s - g_slow) > 0.001f) time_scale(g_slow);   // the game set it back: slow again
        // 2026-12-16: at 16 % the speed read 2.00 right after it was set (twice; at 5 % always 0.05): one line a second
        // into each slow shot says what it reads by then
        static float said_for = -1.0f;
        if (now_s() - g_slow_since > 1.0f && said_for != g_slow_since) {
            said_for = g_slow_since;
            LOGI("%s fireclip: a second into the slow shot the time scale reads %.2f (wanted %.2f), clip frame %.1f", TAG, s, g_slow, g_frame);
        }
        // the clip's frame, never backwards within one slow shot (a read of -2 or 2 mid-shot is not where the clip is)
        if (MO* l = gl) {
            const float f = floatish(get_frame(), l, g_frame);
            if (f >= g_frame && f <= g_gun_hold.end + 1.0f) g_frame = f;
        }
        return;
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

bool shot(float& frame) {
    if (g_st == St::HELD) { frame = g_frame; return true; }   // FIRE holds it: the slider's frame
    // 2026-12-16 (Tefa, b239: "play slow still has that jitter in the beginning for the whole arm and gun"; the kick "don't
    // align" with the flash): the log had the kick over 0.1-0.3 s into every slow shot, the shot itself running 13 s
    // [measured, 9 slow shots]. During PLAY SLOW the kick follows the slowed clip's own frame, the whole shot long.
    if (g_st == St::SLOW) { frame = g_frame; return true; }
    if (!g_shot_now) return false;
    frame = g_shot_frame;
    return true;
}

std::string state_json() {
    char buf[256];
    std::snprintf(buf, sizeof buf, ",\"fire\":{\"state\":\"%s\",\"clip\":%u,\"frames\":%.1f,\"frame\":%.2f,\"body\":\"%s\"}", st_name(g_st),
                  g_gun_hold.id, g_gun_hold.end, g_frame, g_st == St::HELD ? body_list().c_str() : "");
    return buf;
}

} // namespace vr8::fireclip
