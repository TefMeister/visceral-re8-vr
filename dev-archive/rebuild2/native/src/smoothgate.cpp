// smoothgate.cpp -- see smoothgate.h
#define _CRT_SECURE_NO_WARNINGS   // plain C file calls, as the other settings readers
#include "smoothgate.h"

#include "base.h"
#include "boltright.h"
#include "breech.h"
#include "bridge.h"
#include "gateload.h"
#include "gun.h"
#include "leftgrip.h"
#include "medhand.h"
#include "paths.h"
#include "puppet.h"
#include "ready.h"
#include "reload.h"
#include "shells.h"
#include "smoothmath.h"
#include "spare.h"
#include "switches.h"
#include "thingslist.h"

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
float g_said = -1.0f, g_said_left = -1.0f;
std::string g_said_gun;
smoothmath::Held g_said_held = smoothmath::Held::GUN;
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
                if (std::strcmp(word, "melee") == 0) { set.melee = a > 0.5f; continue; }
                if (std::strcmp(word, "throw") == 0) { set.thrown = a > 0.5f; continue; }
                if (std::strcmp(word, "bare") == 0) { set.bare = a > 0.5f; continue; }
                if (std::strncmp(word, "ri", 2) == 0) { ++old_lines; continue; }   // 2026-12-26's number per gun: gone (Tefa 2026-12-27)
            }
            // 2026-12-26's first line, "<on 0|1> <strength>": read as the right hand's strength
            if (std::sscanf(line, "%f %f", &a, &b) == 2 && std::isfinite(a) && std::isfinite(b)) { set.right = a > 0.5f ? b : 0.0f; ++old_lines; }
        }
        std::fclose(f);
    }
    if (!(set == g_set) || !g_said_old)
        LOGI("%s smoothgate: smooth.txt: the right hand %.1f, the left hand %.1f (while it steers a long gun held at its front), the single-hand guns %s; melee %s, throwables %s, bare hands %s", TAG,
             set.right, set.left, set.single ? "smoothed too" : "RAW", set.melee ? "ON" : "off", set.thrown ? "ON" : "off", set.bare ? "ON" : "off");
    if (old_lines != 0 && !g_said_old) LOGW("%s smoothgate: smooth.txt holds %d line(s) of the old form (a number per gun is not read any more: right / left / single)", TAG, old_lines);
    g_said_old = true;
    g_set = set;
}

// what the right hand holds. A real gun has a gun core; the knife and the throwables have a transform and none; the med bottle and
// anything no list names is OTHER (raw)
smoothmath::Held held_now(const gun::Now& g) {
    using smoothmath::Held;
    using things::Thing;
    if (medhand::held()) return Held::OTHER;
    if (g.spare) return Held::BARE;   // 2026-12-30 (RE8-273): the gun is the spare, in the other hand
    if (g.transform == nullptr) return bridge::flag(bridge::S_WEAPON) ? Held::OTHER : Held::BARE;   // the script sees a weapon the plugin does not: not bare
    if (g.core != nullptr) return Held::GUN;
    const things::Copy* c = things::of_object(g.id.c_str());
    return c == nullptr ? Held::OTHER : c->thing == Thing::KNIFE ? Held::MELEE : things::throwable(c->thing) ? Held::THROWN : Held::OTHER;
}

const char* held_word(smoothmath::Held h) {
    using smoothmath::Held;
    return h == Held::GUN ? "a gun" : h == Held::MELEE ? "a melee weapon" : h == Held::THROWN ? "a throwable" : h == Held::BARE ? "bare hands" : "a thing with no smoothing";
}

// the left hand has something to do that is not "empty": on the gun, a magazine, a shell, a round, the rifle or the Wolfsbane carried by it
bool left_busy() {
    const int mag = reload::state_code() % 10;   // 2 in the hand, 5 going in, 6 pushed along its path
    return leftgrip::docked() != leftgrip::Part::NONE || mag == 2 || mag == 5 || mag == 6 || shells::in_hand() || breech::round_in_hand()
        || breech::hand_busy() || boltright::active() || gateload::active() || gun::game_reloads();
}
} // namespace

void frame() {
    if (switches::off("handsmooth") || !bridge::live()) { bridge::write(bridge::S_SMOOTH_R, 0.0f); bridge::write(bridge::S_SMOOTH_L, 0.0f); bridge::write(bridge::S_SMOOTH_FREE_L, 0.0f); return; }
    read_file();
    // RE8-344: the left hand's number: the filter on the left controller a long gun is pointed at (lua/visceral_re8_steer.lua)
    bridge::write(bridge::S_SMOOTH_L, smoothmath::clamped(g_set.left));
    const auto& g = gun::now();
    smoothmath::Now n;
    n.held = held_now(g);
    n.in_play = ready::now().hands_are_players;
    const bool changed = g.left && !g.spare;   // 2026-12-31 (RE8-274): the left hand is the gun hand: the two hands' numbers change places
    n.asleep = bridge::flag(changed ? bridge::S_LEFT_ASLEEP : bridge::S_RIGHT_ASLEEP);
    n.puppet = puppet::on();
    n.pistol = g.kind != nullptr && g.kind->shape == gun::Shape::PISTOL;
    n.left_on_gun = leftgrip::docked() != leftgrip::Part::NONE;
    const std::string id = g.id.substr(0, g.id.find('_'));
    const float s = smoothmath::strength(n, g_set);
    // RE8-359: the left hand with nothing in it, "bare hands" ON
    smoothmath::Left l;
    l.in_play = n.in_play; l.puppet = n.puppet;
    l.asleep = bridge::flag(changed ? bridge::S_RIGHT_ASLEEP : bridge::S_LEFT_ASLEEP);
    l.busy = left_busy();
    float left = smoothmath::left_free(l, g_set);
    // RE8-273: the spare in the left hand is a gun in a hand: smoothed as the right hand's pistol is, a quarter of it with the other hand on it
    if (spare::now().out) {
        smoothmath::Now h;
        h.held = smoothmath::Held::GUN; h.in_play = n.in_play; h.asleep = l.asleep; h.puppet = n.puppet; h.pistol = true;
        h.left_on_gun = g.spare && n.left_on_gun;
        left = smoothmath::strength(h, g_set);
    }
    bridge::write(bridge::S_SMOOTH_R, changed ? left : s);
    bridge::write(bridge::S_SMOOTH_FREE_L, changed ? s : left);
    if (left != g_said_left) {
        if (g_said_left >= 0.0f || left > 0.0f) LOGI("%s smoothgate: the left hand, %s, is %s (strength %.1f)", TAG, spare::now().out ? "with the spare in it" : "free", left > 0.0f ? "smoothed" : "RAW", left);
        g_said_left = left;
    }
    if (s != g_said || n.held != g_said_held || (s > 0.0f && id != g_said_gun)) {   // one line when it changes: the guns-only proof is this pair of lines
        g_said = s; g_said_gun = id; g_said_held = n.held;
        if (s > 0.0f && n.held != smoothmath::Held::GUN) LOGI("%s smoothgate: the right hand is smoothed, strength %.1f (%s, switched on in smooth.txt)", TAG, s, held_word(n.held));
        else if (s > 0.0f) LOGI("%s smoothgate: the gun hand is smoothed, strength %.1f (%s%s)", TAG, s, g.kind != nullptr ? g.kind->name : id.c_str(), n.pistol && n.left_on_gun ? ", both hands on the pistol: a quarter" : "");
        else LOGI("%s smoothgate: the gun hand is RAW (%s)", TAG, n.held != smoothmath::Held::GUN ? (std::string("no gun in hand: ") + held_word(n.held)).c_str() : !n.in_play ? "not in play" : n.asleep ? "the controller is asleep" : n.puppet ? "the app places a hand" : n.pistol && !g_set.single ? "a single-hand gun, and those are switched off in smooth.txt" : "the right hand's strength is 0");
    }
}

} // namespace vr8::smoothgate
