// rack.cpp -- see rack.h
#include "rack.h"
#include "ready.h"

#include "ammo.h"
#include "boltright.h"
#include "bridge.h"
#include "eject.h"
#include "gate.h"
#include "gun.h"
#include "partmove.h"
#include "switches.h"

#include <cstdio>
#include <map>

namespace vr8::rack {

namespace {
std::map<std::string, int> g_kept;   // per gun id: the rounds waiting for its rack
bool g_worked = false;               // the part has been at FULL under a hand since the rack became due
std::string g_gun;                   // the gun g_worked belongs to
std::map<std::string, bool> g_pump;  // per pump gun id: its pump is due
int g_last_loaded = -1;              // the pump gun in hand's shells last frame (-1 = not known yet)
bool g_pump_back = false;            // the pump has been at FULL under a hand since it became due

int* kept_now() {
    const gun::Now& g = gun::now();
    if (g.transform == nullptr || g.kind == nullptr) return nullptr;
    auto it = g_kept.find(g.kind->id);
    return it != g_kept.end() && it->second > 0 ? &it->second : nullptr;
}
} // namespace

bool hold_back() {
    const gun::Now& g = gun::now();
    if (switches::off("rack") || switches::off("partmove") || g.kind == nullptr || !g.kind->rack || g.slide == nullptr) return false;
    const int n = ammo::loaded();
    if (n <= 0) return false;
    g_kept[g.kind->id] += n;
    ammo::set_loaded(0);
    ammo::tell_display();
    g_worked = false;
    LOGI("%s rack: the %s was empty: its %d round(s) are kept back until it is racked (the game still sees it empty)", TAG, g.kind->name, n);
    return true;
}

int take_back() {
    int* k = kept_now();
    if (k == nullptr) return 0;
    const int n = *k;
    *k = 0;
    g_worked = false;
    LOGI("%s rack: the magazine leaves before the rack: its %d round(s) go with it", TAG, n);
    return n;
}

void ours(int change) { if (g_last_loaded >= 0) g_last_loaded += change; }

bool due() { return kept_now() != nullptr; }
bool pump_due() {
    const gun::Now& g = gun::now();
    if (g.transform == nullptr || g.kind == nullptr || !(g.kind->pump || g.kind->bolt)) return false;
    auto it = g_pump.find(g.kind->id);
    return it != g_pump.end() && it->second;
}

// PUMP GUNS (step 2): the shells are counted frame to frame; one less = a shot, the first one in = loaded from empty
void pump_frame(const gun::Now& g, bool new_gun) {
    // a bolt-action rifle (the F2) follows the same rule with its bolt: worked after every shot
    if (g.kind == nullptr || !(g.kind->pump || g.kind->bolt) || g.transform == nullptr || switches::off("partmove")) { g_last_loaded = -1; bridge::write(bridge::S_BLOCK_FIRE, 0.0f); partmove::keep_shut(false); return; }
    const int loaded = ammo::loaded();
    if (new_gun) { g_last_loaded = loaded; g_pump_back = false; }
    bool& owed = g_pump[g.kind->id];
    if (loaded >= 0 && g_last_loaded >= 0 && loaded != g_last_loaded) {
        const bool shot = loaded == g_last_loaded - 1 && loaded > 0, first_in = g_last_loaded == 0 && loaded > 0;
        if ((shot || first_in) && !owed) {
            owed = true;
            g_pump_back = false;
            LOGI("%s rack: the %s: %s: its %s is due (%d round(s) in it; no shot until it is worked)", TAG, g.kind->name, shot ? "a shot" : "the first round into an empty gun", g.kind->pump ? "pump" : "bolt", loaded);
        }
        if (loaded == 0 && owed) { owed = false; LOGI("%s rack: the %s is empty: no %s due", TAG, g.kind->name, g.kind->pump ? "pump" : "bolt"); }
    }
    if (loaded >= 0) g_last_loaded = loaded;
    if (owed) {
        const bool held = partmove::by_someone();
        const float p = partmove::pulled();
        if (held && p >= FULL && !g_pump_back) { g_pump_back = true; eject::by_hand(); LOGI("%s rack: the %s's %s is back (%.0f %%): forward again and it is worked", TAG, g.kind->name, g.kind->pump ? "pump" : "bolt", p * 100.0f); }
        if (g_pump_back && (!held || p <= PUMP_HOME)) {
            owed = false;
            g_pump_back = false;
            bridge::pulse(0, 0.8f);
            bridge::pulse(1, 0.5f);
            LOGI("%s rack: the %s is %s: it fires again", TAG, g.kind->name, g.kind->pump ? "PUMPED" : "BOLTED");
        }
    }
    partmove::keep_shut(owed);   // no run of the bolt or the pump by itself after the shot (pump guns too: Tefa 2026-12-22 "yes")
    bridge::write(bridge::S_BLOCK_FIRE, owed || boltright::active() ? 1.0f : 0.0f);   // ... and none while the right hand is on the bolt
}

void frame() {
    if (switches::off("rack")) return;
    // 2026-12-22: the plugin outlives a load. Rounds kept for a rack, and a pump or bolt that was due, belong to the player
    // they were kept for: on a new player (a load, a death, a new scene) they are let go, or a load of an older save
    // handed the gun rounds that save never had.
    static unsigned player_gen = ~0u;
    if (const unsigned gen = ready::now().generation; gen != player_gen) {
        if (player_gen != ~0u && (!g_kept.empty() || !g_pump.empty())) LOGI("%s rack: a new player (a load): the kept rounds and the due pumps of the old one are let go", TAG);
        player_gen = gen; g_kept.clear(); g_pump.clear(); g_last_loaded = -1; g_pump_back = false;
    }
    const gun::Now& g = gun::now();
    const std::string id = g.kind != nullptr ? g.kind->id : "";
    const bool new_gun = id != g_gun;
    if (new_gun) { g_gun = id; g_worked = false; }
    pump_frame(g, new_gun);
    if (kept_now() == nullptr) { g_worked = false; return; }
    const bool held = partmove::by_someone();
    const float p = partmove::pulled();
    if (held && p >= FULL && !g_worked) {
        g_worked = true;
        LOGI("%s rack: the %s's part is pulled (%.0f %%): let go and it is racked", TAG, g.kind->name, p * 100.0f);
    }
    if (!g_worked || (held && p >= HOME)) return;
    g_worked = false;
    const std::string gun_id = id;
    gate::ask(gate::Kind::Reload, [gun_id]() {
        const gun::Now& now = gun::now();
        auto it = g_kept.find(gun_id);
        if (now.kind == nullptr || gun_id != now.kind->id || it == g_kept.end() || it->second <= 0) return;
        const int n = it->second;
        it->second = 0;
        ammo::set_loaded(n);
        g_last_loaded = n;   // a bolt gun: these rounds are the rack's own, not "the first one in" (its bolt was just worked)
        ammo::tell_display();
        partmove::close_now();
        bridge::pulse(0, 0.8f);
        bridge::pulse(1, 0.8f);
        LOGI("%s rack: the %s is RACKED: %d round(s) in, it fires again", TAG, now.kind->name, ammo::loaded());
    });
}

std::string state_json() {
    char text[96];
    const int* k = kept_now();
    std::snprintf(text, sizeof text, ",\"rack\":{\"due\":%s,\"kept\":%d,\"worked\":%s,\"pump\":%s}", k != nullptr ? "true" : "false", k != nullptr ? *k : 0, g_worked ? "true" : "false", pump_due() ? "true" : "false");
    return text;
}

} // namespace vr8::rack
