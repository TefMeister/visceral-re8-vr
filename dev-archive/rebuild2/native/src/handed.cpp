// handed.cpp -- see handed.h
#include "handed.h"

#include "bridge.h"
#include "fingers.h"
#include "gate.h"
#include "gun.h"
#include "jointwriter.h"
#include "paths.h"
#include "ready.h"
#include "sides.h"
#include "spare.h"
#include "switches.h"

#include <cstdio>
#include <cstring>

namespace vr8::handed {

namespace {
constexpr float FILE_EVERY_S = 2.0f;
constexpr const wchar_t *LEFT_JOINT = L"L_Wep", *RIGHT_JOINT = L"R_Wep";
constexpr float ASK_AGAIN_S = 1.0f;         // a request that came to nothing is not made anew every frame

bool g_left = false;                        // the profile
float g_read_at = -1000.0f, g_asked_at = -1000.0f;
MO* g_gun = nullptr;                        // the gun's object whose body hangs on the left hand
MO* g_transform = nullptr;
uint32_t g_item = 0;
unsigned g_hangs = 0, g_backs = 0;
const char* g_why = "right-handed";         // why no gun hangs on the left hand

void read_file() {
    if (now_s() - g_read_at < FILE_EVERY_S) return;
    const bool first = g_read_at < 0.0f;
    g_read_at = now_s();
    bool left = false;
    if (FILE* f = _wfopen(paths::data(L"handed.txt").c_str(), L"r"); f != nullptr) {
        char line[80], word[16];
        while (std::fgets(line, sizeof line, f) != nullptr) {
            if (line[0] == '#' || std::sscanf(line, "%15s", word) != 1) continue;
            left = std::strcmp(word, "left") == 0;
            break;
        }
        std::fclose(f);
    }
    if (left == g_left && !first) return;
    g_left = left;
    if (left || !first) LOGI("%s handed: the gun hand is the %s one", TAG, left ? "LEFT" : "right");
}

// handed.h: a magazine, no bolt
bool fits(const gun::Now& g) { return g.kind != nullptr && g.core != nullptr && g.kind->reload == gun::Reload::MAG && !g.kind->bolt; }

// made by the request gate: the body on that joint, by the gun's own mounting (mirrored for the left)
bool hang(MO* transform, uint32_t item, bool on_left) {
    Vec3 p{};
    Quat q{};
    MO* name = managed_string(on_left ? LEFT_JOINT : RIGHT_JOINT);
    if (name == nullptr || !is_managed(transform) || !spare::mounting(item, on_left, p, q)) return false;
    dyn_ptr(transform, "set_ParentJoint", {(void*)name});
    return jointwriter::mount_item_now(transform, p, q);
}

void ask_back(const char* why) {
    if (g_gun == nullptr) return;
    MO* transform = g_transform;
    const uint32_t item = g_item;
    g_gun = g_transform = nullptr;
    const std::string said = why;
    gate::ask(gate::Kind::GunPick, [transform, item, said]() {
        const bool ok = hang(transform, item, false);
        if (ok) ++g_backs;
        LOGI("%s handed: the gun's body is back on the right hand's joint: %s (%s)", TAG, ok ? "yes" : "NO", said.c_str());
    });
}
} // namespace

bool hung() { return g_gun != nullptr; }
bool hung_on_left(MO* gun) { return gun != nullptr && gun == g_gun; }

void frame() {
    read_file();
    const bool left = g_left && !switches::off("handed");
    sides::person_is_left_handed(left);
    const auto& g = gun::now();
    const auto& player = ready::now();
    if (g_gun != nullptr && !is_managed(g_transform)) { g_gun = g_transform = nullptr; LOGI("%s handed: the gun's body is gone", TAG); }
    g_why = !left ? "right-handed"
          : g.transform == nullptr || g.spare ? "no gun in hand"
          : !fits(g) ? "not a gun of the first form (handed.h)"
          : !player.hands_are_players || bridge::flag(bridge::S_CUTSCENE) || bridge::flag(bridge::S_GAME_ARMS) ? "the game moves the hands"
          : !fingers::empty_hand_known() ? "the empty hand's fingers are not read yet (stand still a second)" : "";
    const bool want = g_why[0] == 0;
    if (g_gun != nullptr && (!want || g_gun != g.object)) ask_back(want ? "another gun" : g_why);
    if (want && g_gun == nullptr && now_s() - g_asked_at > ASK_AGAIN_S) {
        g_asked_at = now_s();
        MO *object = g.object, *transform = g.transform;
        const uint32_t item = spare::item_in_right_place();
        const char* name = g.kind->name;
        gate::ask(gate::Kind::GunPick, [object, transform, item, name]() {
            if (!hang(transform, item, true)) { LOGW("%s handed: the %s (item %u) could not be hung on the left hand", TAG, name, item); hang(transform, item, false); return; }
            g_gun = object; g_transform = transform; g_item = item;
            ++g_hangs;
            LOGI("%s handed: the %s hangs on the left hand", TAG, name);
        });
    }
    if (g_gun != nullptr) g_asked_at = -1000.0f;        // the next gun at once
    // the script shoots and aims by the holder's hand; behind a screen every button is what it was
    bridge::write(bridge::S_GUN_LEFT, g_gun != nullptr && !player.screen_open ? 1.0f : 0.0f);
}

void pose() {
    static unsigned generation = ~0u;
    static MO* joint = nullptr;
    if (g_gun == nullptr) return;
    const auto& player = ready::now();
    if (generation != player.generation) { generation = player.generation; joint = jointwriter::joint_by_name(player.transform, LEFT_JOINT); }
    if (joint != nullptr) jointwriter::joint_local_now(joint, Vec3{0, 0, 0}, Quat{0, 0, 0, 1});     // spare.h: the body's motion carries it away
}

std::string state_json() {
    char t[200];
    std::snprintf(t, sizeof t, ",\"handed\":{\"left\":%s,\"hung\":%s,\"hangs\":%u,\"backs\":%u,\"why\":\"%s\"}", g_left ? "true" : "false", g_gun != nullptr ? "true" : "false", g_hangs, g_backs, g_why);
    return t;
}

} // namespace vr8::handed
