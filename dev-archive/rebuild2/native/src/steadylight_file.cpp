// steadylight_file.cpp -- see steadylight.h: the settings file's lines, apart from the game so the self-test can read them (lighttest.cpp)
#define _CRT_SECURE_NO_WARNINGS
#include "steadylight.h"

#include <cstdio>
#include <cstring>

namespace vr8::steadylight {
namespace {
constexpr float EV_MIN = -4.0f, EV_MAX = 16.0f, CONTRAST_MAX = 3.0f;
}
bool read_line(const char* line, Settings& s) {
    char text[160];
    std::snprintf(text, sizeof text, "%s", line);
    if (char* c = std::strchr(text, '#'); c != nullptr) *c = 0;
    char word[32];
    float v = 0.0f;
    if (std::sscanf(text, "%31s %f", word, &v) != 2 || !std::isfinite(v)) return false;
    if (std::strcmp(word, "hold") == 0) { s.hold = v > 0.5f; return true; }
    if (std::strcmp(word, "grading") == 0) { s.grading = v > 0.5f; return true; }
    if (std::strcmp(word, "ev") == 0 && v >= EV_MIN && v <= EV_MAX) { s.ev = v; return true; }
    if (std::strcmp(word, "contrast") == 0 && v >= 0.0f && v <= CONTRAST_MAX) { s.contrast = v; return true; }
    return false;
}
} // namespace vr8::steadylight
