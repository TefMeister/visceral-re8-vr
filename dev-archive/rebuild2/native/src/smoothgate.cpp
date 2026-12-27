// smoothgate.cpp -- see smoothgate.h
#define _CRT_SECURE_NO_WARNINGS   // plain C file calls, as the other settings readers
#include "smoothgate.h"

#include "base.h"
#include "bridge.h"
#include "gun.h"
#include "leftgrip.h"
#include "paths.h"
#include "puppet.h"
#include "ready.h"
#include "smoothmath.h"
#include "switches.h"

#include <cmath>
#include <cstdio>
#include <cstring>
#include <map>
#include <string>

namespace vr8::smoothgate {

namespace {
constexpr float FILE_EVERY_S = 2.0f;
smoothmath::Settings g_set;
float g_read_at = -100.0f;
float g_said = -1.0f;
std::string g_said_gun;
bool g_said_old = false;

void read_file() {
    const float now = now_s();
    if (now - g_read_at < FILE_EVERY_S) return;
    g_read_at = now;
    smoothmath::Settings set;
    int old_lines = 0;
    if (FILE* f = _wfopen(paths::data(L"smooth.txt").c_str(), L"r"); f != nullptr) {
        char line[160];
        while (std::fgets(line, sizeof line, f) != nullptr) {
            if (char* c = std::strchr(line, '#'); c != nullptr) *c = 0;
            char word[48];
            float a = 0.0f, b = 0.0f;
            if (std::sscanf(line, "%47s %f", word, &a) == 2 && std::isfinite(a)) {
                if (std::strcmp(word, "right") == 0) { set.right = a; continue; }
                if (std::strcmp(word, "left") == 0) { set.left = a; continue; }
                if (std::strcmp(word, "single") == 0) { set.single = a > 0.5f; continue; }
                if (std::strncmp(word, "ri", 2) == 0) { ++old_lines; continue; }   // 2026-12-26's number per gun: gone (Tefa 2026-12-27)
            }
            // 2026-12-26's first line, "<on 0|1> <strength>": read as the right hand's strength
            if (std::sscanf(line, "%f %f", &a, &b) == 2 && std::isfinite(a) && std::isfinite(b)) { set.right = a > 0.5f ? b : 0.0f; ++old_lines; }
        }
        std::fclose(f);
    }
    if (!(set == g_set) || !g_said_old)
        LOGI("%s smoothgate: smooth.txt: the right hand %.1f, the left hand %.1f (while it steers a long gun held at its front), the single-hand guns %s", TAG, set.right, set.left, set.single ? "smoothed too" : "RAW");
    if (old_lines != 0 && !g_said_old) LOGW("%s smoothgate: smooth.txt holds %d line(s) of the old form (a number per gun is not read any more: right / left / single)", TAG, old_lines);
    g_said_old = true;
    g_set = set;
}
} // namespace

void frame() {
    if (switches::off("handsmooth") || !bridge::live()) { bridge::write(bridge::S_SMOOTH_R, 0.0f); bridge::write(bridge::S_SMOOTH_L, 0.0f); return; }
    read_file();
    // RE8-344: the left hand's number: the filter on the left controller a long gun is pointed at (lua/visceral_re8_steer.lua)
    bridge::write(bridge::S_SMOOTH_L, std::isfinite(g_set.left) && g_set.left > 0.0f ? (g_set.left > smoothmath::MAX_STRENGTH ? smoothmath::MAX_STRENGTH : g_set.left) : 0.0f);
    const auto& g = gun::now();
    smoothmath::Now n;
    n.gun = g.transform != nullptr && g.core != nullptr;   // the knife and the throwables have a transform and NO gun core
    n.in_play = ready::now().hands_are_players;
    n.asleep = bridge::flag(bridge::S_RIGHT_ASLEEP);
    n.puppet = puppet::on();
    n.pistol = g.kind != nullptr && g.kind->shape == gun::Shape::PISTOL;
    n.left_on_gun = leftgrip::docked() != leftgrip::Part::NONE;
    const std::string id = g.id.substr(0, g.id.find('_'));
    const float s = smoothmath::strength(n, g_set);
    bridge::write(bridge::S_SMOOTH_R, s);
    if (s != g_said || (s > 0.0f && id != g_said_gun)) {   // one line when it changes: the guns-only proof is this pair of lines
        g_said = s; g_said_gun = id;
        if (s > 0.0f) LOGI("%s smoothgate: the gun hand is smoothed, strength %.1f (%s%s)", TAG, s, g.kind != nullptr ? g.kind->name : id.c_str(), n.pistol && n.left_on_gun ? ", both hands on the pistol: a quarter" : "");
        else LOGI("%s smoothgate: the gun hand is RAW (%s)", TAG, !n.gun ? "no gun in hand: the knife, a throwable or bare hands" : !n.in_play ? "not in play" : n.asleep ? "the controller is asleep" : n.puppet ? "the app places a hand" : n.pistol && !g_set.single ? "a single-hand gun, and those are switched off in smooth.txt" : "the right hand's strength is 0");
    }
}

} // namespace vr8::smoothgate
