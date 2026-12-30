// haptics.cpp -- see haptics.h.
#include "haptics.h"

#include "bridge.h"
#include "leftgrip.h"
#include "paths.h"
#include "sides.h"
#include "switches.h"

#include <cstdio>
#include <filesystem>

namespace vr8::haptics {
namespace {
constexpr float DEFAULT_SCALE = 0.8f, CHECK_S = 1.0f;
float g_scale = DEFAULT_SCALE, g_checked = -1000.0f;
std::filesystem::file_time_type g_time{};
bool g_had = false;

void read_file() {
    const float now = now_s();
    if (now - g_checked < CHECK_S) return;
    g_checked = now;
    std::error_code ec;
    const auto path = paths::data(L"rumble.txt");
    const auto t = std::filesystem::last_write_time(path, ec);
    if (ec) { if (g_had) { g_had = false; g_scale = DEFAULT_SCALE; LOGI("%s haptics: rumble.txt is gone: strength %.2f", TAG, g_scale); } return; }
    if (g_had && t == g_time) return;
    g_time = t; g_had = true;
    FILE* f = _wfopen(path.c_str(), L"r");
    float v = DEFAULT_SCALE;
    if (f != nullptr) { if (std::fscanf(f, "%f", &v) != 1) v = DEFAULT_SCALE; std::fclose(f); }
    g_scale = v < 0.0f ? 0.0f : v > 1.5f ? 1.5f : v;
    LOGI("%s haptics: rumble.txt: strength %.2f", TAG, g_scale);
}
} // namespace

void pose() {
    read_file();
    bridge::write(bridge::S_LEFT_ON_GUN, leftgrip::docked() != leftgrip::Part::NONE && !sides::work_hand().right() ? 1.0f : 0.0f);   // the LEFT hand on a gun in the right one
    bridge::write(bridge::S_RUMBLE_SCALE, 1.0f + g_scale);   // +1: the script tells "the plugin wrote it" from a bare 0
}
} // namespace vr8::haptics
