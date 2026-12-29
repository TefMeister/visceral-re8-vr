// medhand.cpp -- see medhand.h
#include "medhand.h"

#include "base.h"
#include "bridge.h"
#include "gate.h"
#include "gun.h"
#include "gunpick.h"
#include "heal.h"
#include "jointwriter.h"
#include "medrules.h"
#include "ready.h"
#include "switches.h"
#include "things.h"

#include <cstdio>

namespace vr8::medhand {

namespace {
// praydog's turns for the bottle (RE8VR.hpp re8_medicine_rotation), x y z w
constexpr Quat BOTTLE_TURN{0.409f, 0.222f, 0.504f, 0.728f};
constexpr float COUNT_EVERY_S = 0.1f;

medrules::Bottle g_bottle;
MO* g_item = nullptr;                      // the med item whose bottle is in the hand
bool g_ask = false, g_pending = false;     // pending: the gate has a take to make
std::string g_who;
unsigned g_generation = ~0u;
int g_count = -1;
float g_count_at = -1.0f;
unsigned g_taken = 0, g_drunk = 0, g_back = 0, g_refused = 0;

void* arg_bool(bool v) { return (void*)(uintptr_t)(v ? 1 : 0); }
bool on() { return !switches::off("medhand") && !switches::off("heal"); }
MO* object_of(MO* item) { return is_managed(item) ? field_obj(item, "<owner>k__BackingField") : nullptr; }
MO* transform_of(MO* object) {
    MO* tf = nullptr;
    return is_managed(object) && gunpick::call(object, "get_Transform", {}, &tf) && is_managed(tf) ? tf : nullptr;
}
// is it the bottle that hangs in the hand: the object of the mesh the player's mesh controller holds as its weapon
bool shown(MO* item) {
    MO* meshes = gunpick::player_part("get_playerMeshController");
    MO* mesh = meshes != nullptr ? field_obj(meshes, "WeaponMesh") : nullptr;
    MO* object = nullptr;
    return is_managed(mesh) && gunpick::call(mesh, "get_GameObject", {}, &object) && object != nullptr && object == object_of(item);
}
void refuse(const std::string& who, const char* why) {
    ++g_refused;
    bridge::pulse(1, 0.2f);
    LOGI("%s med: %s: %s", TAG, who.c_str(), why);
}
void sleep(MO* item) { if (is_managed(item)) gunpick::call(item, "setActive", {arg_bool(false)}); }

// ---- made by the gate -------------------------------------------------------------------------------------------
void take(const std::string& who) {
    g_pending = false;
    MO* item = things::in_case(things::Thing::MED);
    if (item == nullptr) { refuse(who, "no med in the case: nothing taken"); return; }
    MO* object = object_of(item);
    MO* equip = gunpick::player_part("get_equipController");
    if (!is_managed(object) || equip == nullptr) { refuse(who, object == nullptr ? "the med has no object of its own: nothing taken" : "no equip controller: nothing taken"); return; }
    const bool awake = gunpick::call(item, "setActive", {arg_bool(true)});
    gunpick::put_away(who.c_str());
    const bool in_hand = gunpick::call(equip, "equipObject", {object});
    if (!in_hand) { sleep(item); refuse(who, "equipObject is missing or threw: nothing taken"); return; }
    g_item = item;
    g_bottle.took(now_s());
    ++g_taken;
    bridge::pulse(1, 0.6f);
    LOGI("%s med: %s: the bottle is in the right hand (%d in the case%s); RT drinks it, the same spot puts it back", TAG, who.c_str(), things::count(things::Thing::MED), awake ? "" : "; setActive was refused");
}
void put_back(const char* why) {
    ++g_back;
    if (gun::now().transform == nullptr) gunpick::put_away("med");   // (a weapon the game has put there meanwhile stays)
    sleep(g_item);
    g_item = nullptr;
    LOGI("%s med: the bottle is out of the hand (%s)", TAG, why);
}
void hang() {
    MO* object = object_of(g_item);
    MO* equip = gunpick::player_part("get_equipController");
    if (!g_bottle.held || !is_managed(object) || equip == nullptr || shown(g_item)) return;
    const bool ok = gunpick::call(equip, "equipObject", {object});
    if (static int told = 0; told++ < 20) LOGI("%s med: the game had emptied the hand (the old gun put away late): the bottle is hung there again, try %d (equipObject %s)", TAG, g_bottle.hung, ok ? "called" : "missing or threw");
}
void drink() {
    if (!is_managed(g_item)) return;
    uint8_t full = 0;
    if (gunpick::call(gunpick::player_status(), "get_isMaxHealth", {}, nullptr, &full, sizeof full) && full != 0) { refuse("RT", "the health is full: nothing drunk, the bottle stays"); return; }
    MO* change = gunpick::player_part("get_playerWeaponChange");
    const int have = things::count(things::Thing::MED);
    if (change == nullptr || !gunpick::call(change, "requestUseItem", {g_item, arg_bool(false), arg_bool(false)})) { refuse("RT", "requestUseItem is missing or threw: nothing drunk"); return; }
    g_bottle.drinks(have, now_s());
    g_count_at = -1.0f;
    bridge::pulse(1, 0.6f);
    LOGI("%s med: RT: drunk (%d in the case before it)", TAG, have);
}
} // namespace

void ask(const char* who) {
    if (!on()) { heal::ask(who); return; }
    g_ask = true;
    g_who = who;
}

bool held() { return g_bottle.held; }

void leave() {
    if (!g_bottle.held) return;
    g_bottle.gone();
    put_back("a weapon is drawn");
}

void frame() {
    using medrules::Act;
    bridge::write(bridge::S_OWN_MED, on() ? 1.0f : 0.0f);
    const auto& player = ready::now();
    if (player.generation != g_generation) {   // a load: that player's bottle is not this one's
        g_generation = player.generation;
        g_bottle = {};
        g_item = nullptr;
        g_ask = g_pending = false;
    }
    if (!on()) { g_ask = false; return; }
    const float now = now_s();
    medrules::In in;
    in.ask = g_ask && !g_pending;
    in.rt = bridge::flag(bridge::S_R_TRIGGER);
    in.in_play = bridge::live() && player.hands_are_players && !player.screen_open && !bridge::flag(bridge::S_CUTSCENE);
    in.weapon = gun::now().transform != nullptr;
    in.shown = g_bottle.held && shown(g_item);
    if (g_bottle.drinking && (g_count_at < 0.0f || now - g_count_at >= COUNT_EVERY_S)) { g_count_at = now; g_count = things::count(things::Thing::MED); }
    in.count = g_bottle.drinking ? g_count : -1;
    in.now = now;
    g_ask = false;
    const bool was_drinking = g_bottle.drinking;
    const int before = g_bottle.before;
    switch (g_bottle.step(in)) {
    case Act::TAKE:
        g_pending = true;
        gate::ask(gate::Kind::GunPick, [who = g_who]() { take(who); });
        break;
    case Act::HANG: gate::ask(gate::Kind::GunPick, []() { hang(); }); break;
    case Act::DRINK: gate::ask(gate::Kind::GunPick, []() { drink(); }); break;
    case Act::BACK:
        if (was_drinking) {
            if (in.count >= 0 && in.count < before) { ++g_drunk; LOGI("%s med: drunk: %d in the case before, %d now", TAG, before, in.count); }
            else LOGW("%s med: RT was pulled and the case still holds %d (it held %d)", TAG, in.count, before);
        }
        gate::ask(gate::Kind::GunPick, [was_drinking]() { put_back(was_drinking ? "it was drunk" : "put back"); });
        break;
    case Act::FORGET: gate::ask(gate::Kind::GunPick, []() { sleep(g_item); g_item = nullptr; LOGI("%s med: the hand holds something else, or the game took the bottle: forgotten", TAG); }); break;
    case Act::NONE: break;
    }
    if (g_bottle.held && in.in_play) bridge::write(bridge::S_BLOCK_FIRE, 1.0f);   // RT is the bottle's, not the game's
}

void pose() {
    if (!g_bottle.held || g_bottle.drinking || !ready::now().hands_are_players) return;   // the drink's own motion turns it itself
    if (MO* tf = transform_of(object_of(g_item)); tf != nullptr) jointwriter::ask_item_turn(jointwriter::Owner::HeldItem, tf, BOTTLE_TURN);
}

std::string state_json() {
    char t[128];
    std::snprintf(t, sizeof t, ",\"med\":{\"held\":%s,\"drinking\":%s,\"taken\":%u,\"drunk\":%u,\"back\":%u,\"refused\":%u}", g_bottle.held ? "true" : "false",
                  g_bottle.drinking ? "true" : "false", g_taken, g_drunk, g_back, g_refused);
    return t;
}

} // namespace vr8::medhand
