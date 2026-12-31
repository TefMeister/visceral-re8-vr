// gamevalues.cpp -- see gamevalues.h. The MCP Game Bridge in Village's mod; every value is a number in a tuning file.
#define _CRT_SECURE_NO_WARNINGS   // plain C file calls, as puppet.cpp and leftgrip.cpp
#include "gamevalues.h"

#include "base.h"
#include "fingersettings.h"
#include "backspots.h"
#include "holsters.h"
#include "paths.h"
#include "switches.h"

extern "C" {
#include "gamebridge/bridge.h"
}

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>

namespace vr8::gamevalues {
namespace {

constexpr const char* HOST = "Visceral RE8";
constexpr int FILE_MAX = 19;                 // no tuning file has more numbers than this (fingerwall.txt: 19 since 2026-12-31)
constexpr float CM = 0.01f;                  // a file number in cm, handed out in metres
constexpr float PLAIN = 1.0f;                // a file number handed out as it is
constexpr float MM = 0.001f;                 // a file number in mm, handed out in metres (fingerwall.txt)

// A tuning file as its owner reads it: this many numbers, these when the file or a number is missing. The defaults
// are the owners' own (reload.cpp WELL_CM, PULL_OUT_CM, POUCH_CM; wall.cpp HAND_CM, ARM_CM, PALM_CM) and matter only
// when a file is missing, which an install never leaves.
struct File { const wchar_t* name; int count; float fallback[FILE_MAX]; };
const File RELOAD{L"reload.txt", 6, {7.0f, 8.0f, -20.0f, -62.0f, 2.0f, 15.0f}};
const File WALL{L"wall.txt", 5, {1.0f, 4.5f, 4.0f, 7.0f, 0.0f}};
// 2026-12-17 (RE8-160): the four weapon holster spots, right / up / forward / size in cm each, holsters.h's TABLE order
namespace HS = vr8::holsters;
constexpr File holster_file() {
    File f{HS::FILE_NAME, HS::SPOTS * 4, {}};
    for (int s = 0; s < HS::SPOTS; ++s) {
        f.fallback[s * 4 + 0] = HS::TABLE[s].right_cm; f.fallback[s * 4 + 1] = HS::TABLE[s].up_cm;
        f.fallback[s * 4 + 2] = HS::TABLE[s].fwd_cm; f.fallback[s * 4 + 3] = HS::TABLE[s].size_cm;
    }
    return f;
}
const File HOLSTERS = holster_file();
// 2026-12-25 (RE8-270): the two spots on the back, the same four numbers each, a file of their own
namespace BS = vr8::backspots;
const File BACKSPOTS{BS::FILE_NAME, BS::SPOTS * 4, {BS::TABLE[0].right_cm, BS::TABLE[0].up_cm, BS::TABLE[0].fwd_cm, BS::TABLE[0].size_cm,
                                                    BS::TABLE[1].right_cm, BS::TABLE[1].up_cm, BS::TABLE[1].fwd_cm, BS::TABLE[1].size_cm}};
static_assert(HS::SPOTS * 4 <= FILE_MAX, "holsters.txt has more numbers than FILE_MAX");
// 2026-12-17 (RE8-164 stage 2): the finger shapes' file; its numbers, ends and sentences are fingersettings.h's table
namespace FS = vr8::fingersettings;
constexpr File finger_file() {
    File f{FS::FILE_NAME, FS::COUNT, {}};
    for (int i = 0; i < FS::COUNT; ++i) f.fallback[i] = FS::TABLE[i].fallback;
    return f;
}
const File FINGER_FILE = finger_file();
static_assert(FS::COUNT <= FILE_MAX, "fingerwall.txt has more numbers than FILE_MAX");
static_assert(FS::COUNT == 19, "VALUES below lists fingerwall.txt's numbers one by one: add a FINGER_VALUE for a new one");
constexpr float finger_scale(int i) { return FS::TABLE[i].unit == FS::Unit::MM ? MM : FS::TABLE[i].unit == FS::Unit::CM ? CM : PLAIN; }

// One registered value: number `index` of `file`, times `scale`, kept inside lo..hi (the file's own units: the same
// limits its owner clamps to, so the bridge never shows a number the game is not using).
struct Value { const char* name; const File* file; int index; float scale, lo, hi; const char* help; };
Value VALUES[] = {
    {"holster.pouch_right", &RELOAD, 2, CM, -60.0f, 60.0f, "the ammo pouch: metres to the right of the head (left is negative), turned with the head's left / right only [kept]"},
    {"holster.pouch_up", &RELOAD, 3, CM, -120.0f, 0.0f, "the ammo pouch: metres above the head (negative = below it) [kept]"},
    {"holster.pouch_fwd", &RELOAD, 4, CM, -60.0f, 60.0f, "the ammo pouch: metres in front of the head [kept]"},
    {"holster.pouch_size", &RELOAD, 5, CM, 5.0f, 40.0f, "the ammo pouch: its radius, metres: the left hand takes a spare magazine inside it [kept]"},
    // 2026-12-17 (RE8-160): the weapon holsters (holsters.txt); the Holsters tab makes one row per <spot>_right it finds
    {"holster.right_shoulder_right", &HOLSTERS, 0, CM, HS::RIGHT_LO, HS::RIGHT_HI, "the right shoulder holster: metres to the right of the head (left is negative), turned with the head's left / right only [kept]"},
    {"holster.right_shoulder_up", &HOLSTERS, 1, CM, HS::UP_LO, HS::UP_HI, "the right shoulder holster: metres above the head (negative = below it) [kept]"},
    {"holster.right_shoulder_fwd", &HOLSTERS, 2, CM, HS::FWD_LO, HS::FWD_HI, "the right shoulder holster: metres in front of the head [kept]"},
    {"holster.right_shoulder_size", &HOLSTERS, 3, CM, HS::SIZE_LO, HS::SIZE_HI, "the right shoulder holster: its radius, metres: the right hand is in it inside this [kept]"},
    {"holster.right_hip_right", &HOLSTERS, 4, CM, HS::RIGHT_LO, HS::RIGHT_HI, "the right hip holster: metres to the right of the head (left is negative), turned with the head's left / right only [kept]"},
    {"holster.right_hip_up", &HOLSTERS, 5, CM, HS::UP_LO, HS::UP_HI, "the right hip holster: metres above the head (negative = below it) [kept]"},
    {"holster.right_hip_fwd", &HOLSTERS, 6, CM, HS::FWD_LO, HS::FWD_HI, "the right hip holster: metres in front of the head [kept]"},
    {"holster.right_hip_size", &HOLSTERS, 7, CM, HS::SIZE_LO, HS::SIZE_HI, "the right hip holster: its radius, metres: the right hand is in it inside this [kept]"},
    {"holster.left_hip_right", &HOLSTERS, 8, CM, HS::RIGHT_LO, HS::RIGHT_HI, "the left hip holster: metres to the right of the head (left is negative), turned with the head's left / right only [kept]"},
    {"holster.left_hip_up", &HOLSTERS, 9, CM, HS::UP_LO, HS::UP_HI, "the left hip holster: metres above the head (negative = below it) [kept]"},
    {"holster.left_hip_fwd", &HOLSTERS, 10, CM, HS::FWD_LO, HS::FWD_HI, "the left hip holster: metres in front of the head [kept]"},
    {"holster.left_hip_size", &HOLSTERS, 11, CM, HS::SIZE_LO, HS::SIZE_HI, "the left hip holster: its radius, metres: the right hand is in it inside this [kept]"},
    {"holster.left_shoulder_right", &HOLSTERS, 12, CM, HS::RIGHT_LO, HS::RIGHT_HI, "the left shoulder holster: metres to the right of the head (left is negative), turned with the head's left / right only [kept]"},
    {"holster.left_shoulder_up", &HOLSTERS, 13, CM, HS::UP_LO, HS::UP_HI, "the left shoulder holster: metres above the head (negative = below it) [kept]"},
    {"holster.left_shoulder_fwd", &HOLSTERS, 14, CM, HS::FWD_LO, HS::FWD_HI, "the left shoulder holster: metres in front of the head [kept]"},
    {"holster.left_shoulder_size", &HOLSTERS, 15, CM, HS::SIZE_LO, HS::SIZE_HI, "the left shoulder holster: its radius, metres: the right hand is in it inside this [kept]"},
    {"holster.right_back_right", &BACKSPOTS, 0, CM, HS::RIGHT_LO, HS::RIGHT_HI, "the med drink on the right of the back: metres to the right of the head (left is negative), turned with the head's left / right only [kept]"},
    {"holster.right_back_up", &BACKSPOTS, 1, CM, HS::UP_LO, HS::UP_HI, "the med drink on the right of the back: metres above the head (negative = below it) [kept]"},
    {"holster.right_back_fwd", &BACKSPOTS, 2, CM, HS::FWD_LO, HS::FWD_HI, "the med drink on the right of the back: metres in front of the head (negative = behind it) [kept]"},
    {"holster.right_back_size", &BACKSPOTS, 3, CM, HS::SIZE_LO, HS::SIZE_HI, "the med drink on the right of the back: its radius, metres [kept]"},
    {"holster.left_back_right", &BACKSPOTS, 4, CM, HS::RIGHT_LO, HS::RIGHT_HI, "the spare handgun on the left of the back: metres to the right of the head (left is negative), turned with the head's left / right only [kept]"},
    {"holster.left_back_up", &BACKSPOTS, 5, CM, HS::UP_LO, HS::UP_HI, "the spare handgun on the left of the back: metres above the head (negative = below it) [kept]"},
    {"holster.left_back_fwd", &BACKSPOTS, 6, CM, HS::FWD_LO, HS::FWD_HI, "the spare handgun on the left of the back: metres in front of the head (negative = behind it) [kept]"},
    {"holster.left_back_size", &BACKSPOTS, 7, CM, HS::SIZE_LO, HS::SIZE_HI, "the spare handgun on the left of the back: its radius, metres [kept]"},
    {"reload.well", &RELOAD, 0, CM, 2.0f, 30.0f, "a magazine goes in within this many metres of the well (only when zones.json names no well) [kept]"},
    {"reload.pull", &RELOAD, 1, CM, 2.0f, 30.0f, "a released magazine is out of the gun when pulled this many metres [kept]"},
    // 2026-12-11 (b226): the hand wall as collide.* with the tags Enhanced VR Presence's Collision tab builds its rows from
    // (the name is the sentence up to the colon; [switch] = a tick box, [m lo..hi] = a slider in cm; PORTING.md step 10)
    {"collide.on", &WALL, 0, PLAIN, 0.0f, 1.0f, "the hand wall pushes: 1 = a hand stops at the other hand and forearm, 0 = it only measures [switch] [kept]"},
    {"collide.show", &WALL, 4, PLAIN, 0.0f, 1.0f, "show the shapes: 1 = the wall's shapes are drawn as grey spheres [switch] [kept]"},
    {"collide.hand", &WALL, 1, CM, 1.0f, 12.0f, "the hand sphere: the radius of the sphere round each hand [m 0.01..0.12] [kept]"},
    {"collide.arm", &WALL, 2, CM, 1.0f, 12.0f, "the forearm spheres: the radius of the spheres along each forearm [m 0.01..0.12] [kept]"},
    // 2026-12-17 (RE8-164 stage 2): the finger shapes (fingerwall.txt, fingersettings.h's table, in its order)
#define FINGER_VALUE(i) {FS::TABLE[i].bridge_name, &FINGER_FILE, i, finger_scale(i), FS::TABLE[i].lo, FS::TABLE[i].hi, FS::TABLE[i].help}
    FINGER_VALUE(0), FINGER_VALUE(1), FINGER_VALUE(2), FINGER_VALUE(3), FINGER_VALUE(4), FINGER_VALUE(5), FINGER_VALUE(6), FINGER_VALUE(7),
    FINGER_VALUE(8), FINGER_VALUE(9), FINGER_VALUE(10), FINGER_VALUE(11), FINGER_VALUE(12), FINGER_VALUE(13), FINGER_VALUE(14), FINGER_VALUE(15),
    FINGER_VALUE(16), FINGER_VALUE(17), FINGER_VALUE(18),   // 2026-12-19 (RE8-199): fingers meet the gun, the gun's air
#undef FINGER_VALUE
    {"collide.palm", &WALL, 3, CM, 0.0f, 15.0f, "the palm from the wrist: how far the hand sphere's middle sits past the wrist [m 0..0.15] [kept]"},
};

char g_series[64] = "";

void read(const File& f, float out[FILE_MAX]) {
    for (int i = 0; i < f.count; i++) out[i] = f.fallback[i];
    FILE* in = _wfopen(paths::data(f.name).c_str(), L"r");
    if (in == nullptr) return;
    for (int i = 0; i < f.count; i++) {
        float x = 0.0f;
        if (std::fscanf(in, "%f", &x) != 1 || !std::isfinite(x)) break;
        out[i] = x;
    }
    std::fclose(in);
}

// F-373 (2026-12-17): each number keeps the look the file gave it ("6.0" stays "6.0", "7" stays "7"), and the line
// ends in LF as the build's own file, so the builds check does not see a file changed when no number is
// 2026-12-21 (F-373 again, fingerwall.txt): also says how many numbers the file holds, so a set writes no more than that
int dotted(const File& f, bool out[FILE_MAX]) {
    for (int i = 0; i < FILE_MAX; i++) out[i] = false;
    FILE* in = _wfopen(paths::data(f.name).c_str(), L"r");
    if (in == nullptr) return 0;
    char word[64];
    int have = 0;
    for (int i = 0; i < f.count && std::fscanf(in, "%63s", word) == 1; i++, have++) out[i] = std::strchr(word, '.') != nullptr;
    std::fclose(in);
    return have;
}

// the whole file again, through a temporary one, so its owner never reads half a line
// 2026-12-21 (F-373 again): an older file with fewer numbers than the table (b283's fingerwall.txt holds 16 of 18) is
// written back with its own count, the set number's place included: the numbers it lacked stay the reader's fallbacks
// instead of being added, so a set and a set back leave the file as it was (the builds check saw it grow by "1 0.5")
bool write(const File& f, const float v[FILE_MAX], int index) {
    bool dot[FILE_MAX];
    const int have = dotted(f, dot);
    const int count = have == 0 ? f.count : std::clamp(std::max(have, index + 1), 1, f.count);   // no file yet: all of them
    const std::wstring path = paths::data(f.name), tmp = path + L".bridge-new";
    FILE* out = _wfopen(tmp.c_str(), L"wb");
    if (out == nullptr) return false;
    for (int i = 0; i < count; i++) {
        const float n = std::round(v[i] * 10.0f) / 10.0f;
        const bool whole = std::fabs(n - std::round(n)) < 0.001f;
        if (i > 0) std::fputc(' ', out);
        std::fprintf(out, whole && dot[i] ? "%.1f" : "%g", n + 0.0f);   // + 0.0f: never minus zero
    }
    std::fprintf(out, "\n");
    std::fclose(out);
    return MoveFileExW(tmp.c_str(), path.c_str(), MOVEFILE_REPLACE_EXISTING) != 0;
}

void get_value(char* out, size_t room, void* ctx) {
    const Value& v = *static_cast<const Value*>(ctx);
    float n[FILE_MAX];
    read(*v.file, n);
    std::snprintf(out, room, "%g", std::clamp(n[v.index], v.lo, v.hi) * v.scale);
}

int set_value(const char* text, void* ctx) {
    const Value& v = *static_cast<const Value*>(ctx);
    char* end = nullptr;
    const float x = std::strtof(text, &end);
    if (end == text || !std::isfinite(x)) return -1;
    float n[FILE_MAX];
    read(*v.file, n);
    n[v.index] = std::clamp(x / v.scale, v.lo, v.hi);
    return write(*v.file, n, v.index) ? 0 : -1;
}

} // namespace

void start(const char* series) {
    if (switches::off("gamevalues")) { LOGI("%s gamevalues: switched off in off.txt, no game bridge", TAG); return; }
    std::snprintf(g_series, sizeof g_series, "%s", series);
    for (Value& v : VALUES) bridge_var_fn(v.name, get_value, set_value, &v, v.help);
    bridge_var_str("mod.series", g_series, sizeof g_series, 0, "which Visceral RE8 this is");
    const bool up = bridge_start(HOST, series) != 0;
    LOGI("%s gamevalues: the MCP Game Bridge %s, %d values (each a number in a tuning file)", TAG,
         up ? "answers on its pipe" : "did NOT start", (int)(sizeof VALUES / sizeof VALUES[0]));
}

} // namespace vr8::gamevalues
