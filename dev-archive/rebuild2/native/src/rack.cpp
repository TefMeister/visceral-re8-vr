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
#include "shells.h"
#include "sides.h"
#include "switches.h"

#include <algorithm>
#include <cstdio>
#include <map>

namespace vr8::rack {

namespace {
std::map<std::string, int> g_owed;   // per gun id: what its seated magazine gets at the rack: a NUMBER, the rounds are in the carried ammo
std::map<std::string, int> g_kept;   // per gun id: rounds the carried ammo would not take, held here until the rack
bool g_worked = false;               // the part has been at FULL under a hand since the rack became due
std::string g_gun;                   // the gun g_worked belongs to
std::map<std::string, bool> g_pump;  // per pump gun id: its pump is due
int g_last_loaded = -1;              // the pump gun in hand's shells last frame (-1 = not known yet)
bool g_pump_back = false;            // the pump has been at FULL under a hand since it became due

int number(const std::map<std::string, int>& of, const std::string& id) { auto it = of.find(id); return it != of.end() ? it->second : 0; }
int held_now() { const gun::Now& g = gun::now(); return g.transform == nullptr || g.kind == nullptr ? 0 : number(g_kept, g.kind->id); }
int waiting_now() {                  // owed + held for the gun in hand; 0 = no rack due
    const gun::Now& g = gun::now();
    return g.transform == nullptr || g.kind == nullptr ? 0 : number(g_owed, g.kind->id) + number(g_kept, g.kind->id);
}
} // namespace

bool wanted() {
    const gun::Now& g = gun::now();
    return !switches::off("rack") && !switches::off("partmove") && g.kind != nullptr && g.kind->rack && g.slide != nullptr;
}

void owe(int own, int top_up) {
    const gun::Now& g = gun::now();
    if (g.kind == nullptr || own + top_up <= 0) return;
    const int given = ammo::give_to_carried(ammo::bullet(), own);   // own = 0 is the usual case: nothing to give
    if (given < own) g_kept[g.kind->id] += own - given;
    g_owed[g.kind->id] = given + std::max(0, top_up);
    ammo::tell_display();
    g_worked = false;
    LOGI("%s rack: the %s was empty: its magazine's %d round(s) wait in the carried ammo until it is racked (%d given back to it, %d held here; the game still sees it empty)",
         TAG, g.kind->name, given + std::max(0, top_up), given, own - given);
}

int take_back(int* from_carried) {
    *from_carried = 0;
    if (waiting_now() == 0) return 0;
    const std::string id = gun::now().kind->id;
    const int owed = number(g_owed, id), held = number(g_kept, id);
    g_owed.erase(id);
    g_kept.erase(id);
    *from_carried = std::min(owed, std::max(0, ammo::carried()));   // never more than there are: another gun may have used some
    g_worked = false;
    LOGI("%s rack: the magazine leaves before the rack: %d round(s) go with it (%d of the %d owed out of the carried ammo, %d held here)", TAG, *from_carried + held, *from_carried, owed, held);
    return held;
}

void ours(int change) { if (g_last_loaded >= 0) g_last_loaded += change; }

bool due() { return waiting_now() > 0; }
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
        const bool fired = loaded == g_last_loaded - 1, shot = fired && loaded > 0, first_in = g_last_loaded == 0 && loaded > 0;
        if (fired) eject::shot();   // the last round too: its case is in the gun like any other's (RE8-254)
        if ((shot || first_in) && !owed) {
            owed = true;
            g_pump_back = false;
            LOGI("%s rack: the %s: %s: its %s is due (%d round(s) in it; no shot until it is worked)", TAG, g.kind->name, shot ? "a shot" : "the first round into an empty gun", g.kind->pump ? "pump" : "bolt", loaded);
        }
        if (loaded == 0 && owed) { owed = false; LOGI("%s rack: the %s is empty: no %s due", TAG, g.kind->name, g.kind->pump ? "pump" : "bolt"); }
    }
    if (loaded >= 0) g_last_loaded = loaded;
    const bool held = partmove::by_someone();
    const float p = partmove::pulled();
    if (held && p >= FULL && eject::case_in()) eject::by_hand();   // whether or not the pump is due: an empty gun's last case comes out as well
    if (owed) {
        if (held && p >= FULL && !g_pump_back) { g_pump_back = true; LOGI("%s rack: the %s's %s is back (%.0f %%): forward again and it is worked", TAG, g.kind->name, g.kind->pump ? "pump" : "bolt", p * 100.0f); }
        if (g_pump_back && (!held || p <= PUMP_HOME)) {
            owed = false;
            g_pump_back = false;
            bridge::pulse(sides::work_hand().hand, 0.8f);
            bridge::pulse(sides::gun_hand().hand, 0.5f);
            LOGI("%s rack: the %s is %s: it fires again", TAG, g.kind->name, g.kind->pump ? "PUMPED" : "BOLTED");
        }
    }
    // no run of the bolt or the pump by itself after the shot (pump guns too: Tefa 2026-12-22 "yes"). 2026-12-29 (F-725): a pump gun loaded by
    // hand never has it moved by the game at all: its after-shot motion ran the pump after the LAST shot, and after a pump quicker than it
    partmove::keep_shut(owed || (g.kind->pump && shells::by_hand_only()));
    bridge::write(bridge::S_BLOCK_FIRE, owed || boltright::active() ? 1.0f : 0.0f);   // ... and none while the right hand is on the bolt
}

void frame() {
    if (switches::off("rack")) return;
    // 2026-12-22: the plugin outlives a load. A rack, a pump or a bolt that was due belongs to the player it was due for: on a
    // new player (a load, a death, a new scene) it is let go, or a load of an older save handed the gun rounds that save
    // never had. Since shape B that costs no rounds: they are in that player's carried ammo.
    static unsigned player_gen = ~0u;
    if (const unsigned gen = ready::now().generation; gen != player_gen) {
        if (player_gen != ~0u && (!g_owed.empty() || !g_kept.empty() || !g_pump.empty())) LOGI("%s rack: a new player (a load): the due racks and pumps of the old one are let go", TAG);
        player_gen = gen; g_owed.clear(); g_kept.clear(); g_pump.clear(); g_last_loaded = -1; g_pump_back = false;
    }
    const gun::Now& g = gun::now();
    const std::string id = g.kind != nullptr ? g.kind->id : "";
    const bool new_gun = id != g_gun;
    if (new_gun) { g_gun = id; g_worked = false; }
    pump_frame(g, new_gun);
    // a number is only good while the gun is empty: loaded by another way (the game's own reload, the shop), it is forgotten;
    // the rounds were never ours, they stay carried
    if (number(g_owed, id) > 0 && ammo::loaded() > 0) {
        LOGI("%s rack: the %s has %d round(s) in it by another way: its rack is no longer due (%d stay in the carried ammo)", TAG, g.kind->name, ammo::loaded(), number(g_owed, id));
        g_owed.erase(id);
    }
    if (waiting_now() == 0) { g_worked = false; return; }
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
        if (now.kind == nullptr || gun_id != now.kind->id) return;
        const int owed = number(g_owed, gun_id), held = number(g_kept, gun_id);
        if (owed + held <= 0) return;
        g_owed.erase(gun_id);
        g_kept.erase(gun_id);
        if (held > 0) ammo::set_loaded(held);
        const int got = owed > 0 ? ammo::load_from_carried(owed) : 0;
        const int in = std::max(0, ammo::loaded());
        g_last_loaded = in;   // a bolt gun: these rounds are the rack's own, not "the first one in" (its bolt was just worked)
        ammo::tell_display();
        if (in > 0) {
            partmove::close_now();
            bridge::pulse(sides::work_hand().hand, 0.8f);
            bridge::pulse(sides::gun_hand().hand, 0.8f);
        }
        LOGI("%s rack: the %s is RACKED: %d round(s) in, it fires again (%d of %d from the carried ammo, %d held here)%s", TAG, now.kind->name, in, got, owed, held,
             got < owed ? "; the carried ammo no longer had them all" : "");
    });
}

std::string state_json() {
    char text[128];
    const int n = waiting_now();   // "kept": what the rack will give; "held": the part of it that is not in the carried ammo
    std::snprintf(text, sizeof text, ",\"rack\":{\"due\":%s,\"kept\":%d,\"held\":%d,\"worked\":%s,\"pump\":%s}", n > 0 ? "true" : "false", n, held_now(), g_worked ? "true" : "false", pump_due() ? "true" : "false");
    return text;
}

} // namespace vr8::rack
