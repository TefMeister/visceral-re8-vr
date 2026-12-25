// breechset.cpp -- see breechset.h
#define _CRT_SECURE_NO_WARNINGS
#include "breechset.h"

#include "base.h"
#include "paths.h"

#include <cstdio>
#include <cstring>

namespace vr8::breechset {

namespace {
struct Row { const char* name; float value; };
// the old build's numbers (settings.h), first guesses unless a word says otherwise; the drum's swing was never drawn anywhere
Row g_row[COUNT] = {
    {"drum_deg", 85.0f}, {"drum_down_cm", 3.0f}, {"drum_s", 0.12f},
    {"load_x_cm", 0.0f}, {"load_y_cm", 2.0f}, {"load_z_cm", -5.0f}, {"load_s", 0.15f},
    {"barrel_deg", 40.0f}, {"top_x_cm", 0.0f}, {"top_y_cm", 6.9f}, {"top_z_cm", 5.8f},
    {"latch_deg", 28.0f}, {"latch_s", 0.08f},
    {"nudge_cm", 2.0f}, {"beside_x_cm", 0.0f}, {"beside_y_cm", 4.2f}, {"beside_z_cm", 0.0f},
    {"lid_deg", 80.0f}, {"lid_s", 0.12f},
    {"palm_along_cm", 0.0f}, {"palm_across_cm", 0.0f}, {"palm_out_cm", 2.0f}, {"palm_step_cm", 1.3f},   // b178's
    {"palm_left_cm", 0.9f}, {"palm_mess", 1.0f},   // seen in the game 2026-12-25
    {"left_x_cm", 0.0f}, {"left_y_cm", -4.0f}, {"left_z_cm", 0.0f},
    {"cover_x_cm", 0.0f}, {"cover_y_cm", 0.0f}, {"cover_z_cm", -3.0f},
    {"hole_step", -1.0f},
    {"turn_s", 0.15f}, {"hand_turn_deg", 25.0f},
};
float g_at = -10.0f;
} // namespace

float v(Set s) { return g_row[s].value; }

void frame() {
    const float now = now_s();
    if (now - g_at < 2.0f) return;
    g_at = now;
    FILE* f = _wfopen(paths::data(L"breech.txt").c_str(), L"r");
    if (f == nullptr) return;
    char line[256], name[64];
    float x = 0.0f;
    while (std::fgets(line, sizeof line, f) != nullptr) {
        if (line[0] == '#' || std::sscanf(line, "%63s %f", name, &x) != 2 || !std::isfinite(x)) continue;
        for (Row& r : g_row)
            if (std::strcmp(r.name, name) == 0 && r.value != x) { LOGI("%s breech: breech.txt: %s %.2f (was %.2f)", TAG, name, x, r.value); r.value = x; }
    }
    std::fclose(f);
}

} // namespace vr8::breechset
