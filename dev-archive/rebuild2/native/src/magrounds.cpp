// magrounds.cpp -- see magrounds.h
#include "magrounds.h"

#include "ammo.h"
#include "base.h"
#include "gun.h"
#include "magroundsmath.h"
#include "rack.h"
#include "reload.h"
#include "switches.h"

#include <algorithm>
#include <cstdio>
#include <set>

namespace vr8::magrounds {

using magroundsmath::Look;

namespace {
constexpr const char* FLAG = "IsEnableVanishEmptyPartsDisp";
constexpr const char* LIST = "switchVanishEmptyPartsDisp";
constexpr int MESH_PARTS = 256;    // a part number past this is no part
constexpr int MAX_LINES = 60, AGAIN_LINES = 5;

struct Facts {                     // of the gun in hand, read once when it comes
    MO* core = nullptr;            // compared and written only after is_managed (rule 7: dropped with the gun's generation)
    MO* mesh = nullptr;
    int part[MAX]{};
    int n = 0;
};
Facts g_f;
unsigned g_generation = ~0u;
magroundsmath::Rule g_rule;
int g_out = -1, g_again = 0, g_lines = 0;
bool g_told_back = false;          // the first look the game gave after a hand-back is said once each time

bool* flag_of(MO* core) { return (bool*)field_data(core, FLAG); }   // nullptr when the gun has gone (field_data asks is_managed)

bool shown(int part) {
    bool on = false;
    return g_f.mesh != nullptr && dyn_value(g_f.mesh, "getPartsEnable", &on, sizeof on, {(void*)(uintptr_t)part}) && on;
}
void write(bool on) {
    for (int i = 0; i < g_f.n; ++i) dyn_ptr(g_f.mesh, "setPartsEnable", {(void*)(uintptr_t)g_f.part[i], (void*)(uintptr_t)(on ? 1 : 0)});
}
const char* gun_name() { const auto* k = gun::now().kind; return k != nullptr ? k->name : "gun"; }

// the flag back to the game: its lateUpdate shows the gun's own look on the same frame
void hand_back() { if (bool* f = flag_of(g_f.core)) *f = true; }

// another gun in hand (or none): the old one is the game's again FIRST (the same gun may come back, and its flag is read below)
void sync() {
    const auto& g = gun::now();
    if (g.generation == g_generation) return;
    if (g_rule.look != Look::GAME) hand_back();
    g_generation = g.generation;
    g_rule = {};
    g_f = {};
    g_out = -1;
    g_told_back = true;
    if (g.core == nullptr || g.object == nullptr) return;
    const bool* on = flag_of(g.core);
    MO* list = field_obj(g.core, LIST);
    int n = 0;
    if (on != nullptr && *on && list != nullptr && dyn_value(list, "get_Count", &n, sizeof n))
        for (int i = 0; i < n && g_f.n < MAX; ++i) {
            int p = -1;
            if (dyn_value(list, "get_Item", &p, sizeof p, {(void*)(intptr_t)i}) && p >= 0 && p < MESH_PARTS) g_f.part[g_f.n++] = p;
        }
    g_f.core = g.core;
    g_f.mesh = component(g.object, "via.render.Mesh");
    if (g_f.mesh == nullptr) g_f.n = 0;
    static std::set<std::string> told;   // one line per gun per launch
    if (told.insert(g.id).second)
        LOGI("%s magrounds: the %s: %d mesh part(s) are its magazine's rounds (the first: %d)%s", TAG, gun_name(), g_f.n, g_f.n > 0 ? g_f.part[0] : -1,
             g_f.n > 0 ? "" : ": its magazine has one look, full or empty");
}
} // namespace

int parts(int (&out)[MAX]) {
    sync();
    std::copy(g_f.part, g_f.part + g_f.n, out);
    return g_f.n;
}

void frame() {
    sync();
    if (g_f.n == 0 || switches::off("magrounds")) return;
    g_out = reload::rounds_out();
    if (g_rule.step(magroundsmath::wanted(g_out, rack::due()))) {
        if (g_rule.look == Look::GAME) { hand_back(); g_told_back = false; return; }
        const bool was = shown(g_f.part[0]);
        if (bool* f = flag_of(g_f.core)) *f = false;   // the game's switch stands down BEFORE the parts are written
        write(g_rule.look == Look::FULL);
        if (g_lines++ < MAX_LINES)
            LOGI("%s magrounds: the %s's magazine %s: its rounds are %s (they were %s; the gun's own count is %d)", TAG, gun_name(),
                 g_out >= 0 ? "is out" : "is in, its rack is due", g_rule.look == Look::FULL ? "SHOWN" : "HIDDEN", was ? "shown" : "hidden", ammo::loaded());
        return;
    }
    if (g_rule.look == Look::GAME) {
        if (!g_told_back) {        // the frame after the hand-back: what the game made of it
            g_told_back = true;
            if (g_lines++ < MAX_LINES) LOGI("%s magrounds: the %s's look is the game's again: rounds %s with %d in the gun", TAG, gun_name(), shown(g_f.part[0]) ? "shown" : "hidden", ammo::loaded());
        }
        return;
    }
    const bool want = g_rule.look == Look::FULL;
    if (shown(g_f.part[0]) != want) {   // the proof that the flag is enough: this never happens
        write(want);
        if (g_again++ < AGAIN_LINES)
            LOGW("%s magrounds: SOMEBODY switched the %s's rounds %s though the flag is %s: written again (#%d)", TAG, gun_name(), want ? "off" : "on",
                 flag_of(g_f.core) == nullptr ? "GONE" : *flag_of(g_f.core) ? "TRUE again" : "still false", g_again);
    }
}

std::string state_json() {
    char t[160];
    std::snprintf(t, sizeof t, ",\"magrounds\":{\"look\":%d,\"out\":%d,\"part\":%d,\"shown\":%s,\"again\":%d}", (int)g_rule.look, g_out, g_f.n > 0 ? g_f.part[0] : -1,
                  g_f.n > 0 && shown(g_f.part[0]) ? "true" : "false", g_again);
    return t;
}

} // namespace vr8::magrounds
