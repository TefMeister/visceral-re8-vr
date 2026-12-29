// steadylight.cpp -- see steadylight.h
#define _CRT_SECURE_NO_WARNINGS   // plain C file calls, as the other settings readers
#include "steadylight.h"

#include "base.h"
#include "bridge.h"
#include "paths.h"
#include "ready.h"
#include "switches.h"

#include <cstdio>

namespace vr8::steadylight {

namespace {
constexpr float FILE_EVERY_S = 2.0f;
constexpr int AE_ENABLE = 0, AE_DISABLE = 2;   // via.render.ToneMapping.AutoExposure [verified-live 2026-10-29, Village]
constexpr float GAME_CONTRAST = 1.0f;

Settings g_set;
float g_read_at = -100.0f;
bool g_said = false;
MO* g_camera = nullptr;            // the camera the parts below were asked of; a new one (a load) asks again
MO* g_tone = nullptr, *g_grade_ctl = nullptr, *g_ldr = nullptr;
bool g_wrote = false, g_grade_off = false;
float g_game_ev = 0.0f;            // the EV the game had before our first write on this camera, put back when ours goes off
unsigned g_writes = 0;
int g_back_ae = -1;                // what AutoExposure and EV read right after our write
float g_back_ev = 0.0f;

void read_file() {
    const float now = now_s();
    if (now - g_read_at < FILE_EVERY_S) return;
    g_read_at = now;
    Settings s;
    if (FILE* f = _wfopen(paths::data(L"steadylight.txt").c_str(), L"r"); f != nullptr) {
        char line[160];
        while (std::fgets(line, sizeof line, f) != nullptr) read_line(line, s);
        std::fclose(f);
    }
    if (s == g_set && g_said) return;
    g_said = true;
    g_set = s;
    LOGI("%s steadylight: the automatic brightness is %s (EV %.2f, contrast %.2f), the per-area colour grading %s", TAG,
         s.hold ? "HELD" : "the game's own", s.ev, s.contrast, s.grading ? "the game's own" : "off");
}

MO* main_camera() {
    static Call main_view("via.SceneManager", "get_MainView", 0);
    static Call primary_camera("via.SceneView", "get_PrimaryCamera", 0);
    return primary_camera.ptr(main_view.ptr(API::get()->get_native_singleton("via.SceneManager")));
}

void set_auto_exposure(int v) { static Call c("via.render.ToneMapping", "setAutoExposure", 1); c.ptr(g_tone, {(void*)(uintptr_t)v}); }
int auto_exposure() { static Call c("via.render.ToneMapping", "getAutoExposure", 0); int v = -1; return c.value(g_tone, &v, sizeof v) ? v : -1; }
void set_ev(float v) { static Call c("via.render.ToneMapping", "set_EV", 1); c.set_float(g_tone, v); }
float ev() { static Call c("via.render.ToneMapping", "get_EV", 0); float v = 0.0f; return c.value(g_tone, &v, sizeof v) ? v : 0.0f; }
void set_contrast(float v) { static Call c("via.render.ToneMapping", "set_Contrast", 1); c.set_float(g_tone, v); }

void grading(bool on) {
    MO* cc = is_managed(g_ldr) ? dyn_ptr(g_ldr, "get_ColorCorrect") : nullptr;
    for (MO* o : {g_grade_ctl, cc})
        if (is_managed(o)) dyn_ptr(o, "set_Enabled", {(void*)(uintptr_t)(on ? 1 : 0)});
}

void put_back() {
    if (is_managed(g_tone) && g_wrote) {
        set_auto_exposure(AE_ENABLE);
        set_ev(g_game_ev);
        set_contrast(GAME_CONTRAST);
        LOGI("%s steadylight: off: AutoExposure and EV %.2f put back to the game's", TAG, g_game_ev);
    }
    if (g_grade_off) grading(true);
    g_wrote = g_grade_off = false;
}
} // namespace

void pose() {
    if (!bridge::live()) return;
    read_file();
    MO* camera = main_camera();
    if (camera == nullptr) return;
    if (camera != g_camera || !is_managed(g_tone)) {   // a new camera, or its parts are gone with a load
        g_camera = camera;
        MO* go = dyn_ptr(camera, "get_GameObject");
        g_tone = component(go, "via.render.ToneMapping");
        g_grade_ctl = component(go, "app.ColorCorrectController");
        g_ldr = component(go, "via.render.LDRPostProcess");
        g_wrote = g_grade_off = false;
        if (g_tone == nullptr) return;
        g_game_ev = ev();
        LOGI("%s steadylight: the main camera's tone mapping found: AutoExposure %d, EV %.2f; grading %s", TAG, auto_exposure(), g_game_ev,
             g_grade_ctl != nullptr || g_ldr != nullptr ? "found" : "none");
    }
    const bool off = switches::off("steadylight");
    if (off || (!g_set.hold && g_wrote)) put_back();
    if (off) return;
    if (g_set.hold) {
        set_auto_exposure(AE_DISABLE);
        set_ev(g_set.ev);
        if (g_set.contrast > 0.0f) set_contrast(g_set.contrast);
        g_wrote = true;
        if (g_writes++ % 60 == 0) { g_back_ae = auto_exposure(); g_back_ev = ev(); }
    }
    if (!g_set.grading) { grading(false); g_grade_off = true; }
    else if (g_grade_off) { grading(true); g_grade_off = false; }
}

std::string state_json() {
    char b[160];
    std::snprintf(b, sizeof b, ",\"light\":{\"hold\":%s,\"writes\":%u,\"ae\":%d,\"ev\":%.2f,\"game_ev\":%.2f,\"grading_off\":%s}", g_wrote ? "true" : "false", g_writes, g_back_ae,
                  g_back_ev, g_game_ev, g_grade_off ? "true" : "false");
    return b;
}

} // namespace vr8::steadylight
