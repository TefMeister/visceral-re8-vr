// rack.cpp -- see rack.h
#include "rack.h"

#include "ammo.h"
#include "bridge.h"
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

bool due() { return kept_now() != nullptr; }

void frame() {
    if (switches::off("rack")) return;
    const gun::Now& g = gun::now();
    const std::string id = g.kind != nullptr ? g.kind->id : "";
    if (id != g_gun) { g_gun = id; g_worked = false; }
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
    std::snprintf(text, sizeof text, ",\"rack\":{\"due\":%s,\"kept\":%d,\"worked\":%s}", k != nullptr ? "true" : "false", k != nullptr ? *k : 0, g_worked ? "true" : "false");
    return text;
}

} // namespace vr8::rack
