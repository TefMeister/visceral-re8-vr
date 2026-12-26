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
bool g_on = true;
float g_all = smoothmath::DEFAULT_STRENGTH;
std::map<std::string, float> g_guns;      // by the gun's id up to its first "_" ("ri3046")
float g_read_at = -100.0f;
float g_said = -1.0f;
std::string g_said_gun;

void read_file() {
    const float now = now_s();
    if (now - g_read_at < FILE_EVERY_S) return;
    g_read_at = now;
    bool on = true;
    float all = smoothmath::DEFAULT_STRENGTH;
    std::map<std::string, float> guns;
    if (FILE* f = _wfopen(paths::data(L"smooth.txt").c_str(), L"r"); f != nullptr) {
        char line[160];
        bool first = true;
        while (std::fgets(line, sizeof line, f) != nullptr) {
            if (char* c = std::strchr(line, '#'); c != nullptr) *c = 0;
            char word[48];
            float a = 0.0f, b = 0.0f;
            if (first && std::sscanf(line, "%f %f", &a, &b) == 2 && std::isfinite(a) && std::isfinite(b)) { on = a > 0.5f; all = b; first = false; continue; }
            if (std::sscanf(line, "%47s %f", word, &a) == 2 && std::isfinite(a) && std::strncmp(word, "ri", 2) == 0) { guns[word] = a; first = false; }
        }
        std::fclose(f);
    }
    if (on != g_on || all != g_all || guns != g_guns)
        LOGI("%s smoothgate: smooth.txt: %s, strength %.1f for every gun, %d gun(s) with their own", TAG, on ? "on" : "off", all, (int)guns.size());
    g_on = on; g_all = all; g_guns = guns;
}
} // namespace

void frame() {
    if (switches::off("handsmooth") || !bridge::live()) { bridge::write(bridge::S_SMOOTH_R, 0.0f); return; }
    read_file();
    const auto& g = gun::now();
    smoothmath::Now n;
    n.gun = g.transform != nullptr && g.core != nullptr;   // the knife and the throwables have a transform and NO gun core
    n.in_play = ready::now().hands_are_players;
    n.asleep = bridge::flag(bridge::S_RIGHT_ASLEEP);
    n.puppet = puppet::on();
    n.pistol = g.kind != nullptr && g.kind->shape == gun::Shape::PISTOL;
    n.left_on_gun = leftgrip::docked() != leftgrip::Part::NONE;
    float own = g_all;
    const std::string id = g.id.substr(0, g.id.find('_'));
    if (auto it = g_guns.find(id); it != g_guns.end()) own = it->second;
    const float s = smoothmath::strength(n, g_on, own);
    bridge::write(bridge::S_SMOOTH_R, s);
    if (s != g_said || (s > 0.0f && id != g_said_gun)) {   // one line when it changes: the guns-only proof is this pair of lines
        g_said = s; g_said_gun = id;
        if (s > 0.0f) LOGI("%s smoothgate: the gun hand is smoothed, strength %.1f (%s%s)", TAG, s, g.kind != nullptr ? g.kind->name : id.c_str(), n.pistol && n.left_on_gun ? ", both hands on the pistol: a quarter" : "");
        else LOGI("%s smoothgate: the gun hand is RAW (%s)", TAG, !g_on ? "switched off in smooth.txt" : !n.gun ? "no gun in hand: the knife, a throwable or bare hands" : !n.in_play ? "not in play" : n.asleep ? "the controller is asleep" : n.puppet ? "the app places a hand" : "this gun's strength is 0");
    }
}

} // namespace vr8::smoothgate
