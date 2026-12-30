// gunpick.cpp -- see gunpick.h
#include "gunpick.h"

#include "ammo.h"
#include "gate.h"
#include "medhand.h"
#include "ready.h"
#include "switches.h"

#include <cerrno>
#include <algorithm>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <vector>

namespace vr8::gunpick {

// (defined after the anonymous namespace, declared in gunpick.h: call, as_item_core, equip_item)
namespace {
constexpr float OWNED_EVERY_S = 1.0f;      // "guns" for the state file: at most once a second

// the 12 guns of RE8-140's survey (tools/sim/gunsurvey.py GUNS): name, item id
struct Known { const char* name; uint32_t item; };
constexpr Known KNOWN[] = {
    {"LEMI", 97158149u},   {"M1911", 2735256250u},  {"V61", 1157345091u},    {"USM-AI", 3132227914u},
    {"STAKE", 3875003266u}, {"Samurai", 949611560u}, {"F2", 4186049118u},     {"WCX", 3003110346u},
    {"Dragoon", 2146816802u}, {"SYG-12", 241847407u}, {"W870", 738899953u},  {"M1897", 2838037082u},
    {"GM 79", 2576167331u}, {"Wolfsbane", 331140406u}, {"Handcannon PZ", 634755339u},   // 2026-12-25 (RE8-224)
};
const char* name_of(uint32_t id) {
    for (const auto& k : KNOWN) if (k.item == id) return k.name;
    return "an item";
}

std::vector<uint32_t> g_owned;
float g_owned_at = -1000.0f;
bool g_owned_ok = false;

// a method by its full signature ("addItem(app.ItemCore.InstanceWork, System.Boolean, ...)") or its bare name, with this
// many parameters, looked for up the object's parents (ammo.cpp's rule: a bare name alone found the wrong overload in b178)
API::Method* method(MO* o, const char* name, uint32_t params) {
    if (!is_managed(o)) return nullptr;
    const bool signature = std::strchr(name, '(') != nullptr;
    for (auto* td = o->get_type_definition(); td != nullptr; td = td->get_parent_type()) {
        if (signature) {
            API::Method* m = td->find_method(name);
            if (m != nullptr && m->get_num_params() == params) return m;
            continue;
        }
        for (API::Method* m : td->get_methods())
            if (m != nullptr && m->get_num_params() == params && std::strcmp(m->get_name(), name) == 0) return m;
    }
    return nullptr;
}

void* arg_u32(uint32_t v) { return (void*)(uintptr_t)v; }
void* arg_i32(int32_t v) { return (void*)(intptr_t)v; }
void* arg_bool(bool v) { return (void*)(uintptr_t)(v ? 1 : 0); }

MO* inventory_manager() { return API::get()->get_managed_singleton("app.InventoryManager"); }
MO* inventory_of_game() {
    MO* inv = nullptr;
    MO* im = inventory_manager();
    if (im == nullptr || !call(im, "get_activeInventory", {}, &inv) || !is_managed(inv)) return nullptr;
    return inv;
}

// -1 = could not ask, 0 = no, 1 = yes
int has(MO* inv, uint32_t id) {
    uint8_t yes = 0;
    if (!call(inv, "hasItem", {arg_u32(id), arg_bool(false), arg_bool(false)}, nullptr, &yes, sizeof yes)) return -1;
    return yes != 0 ? 1 : 0;
}

// the item in the case as an app.ItemCore (findItems may hand back a wrapper with the core in a field)
MO* item_core(MO* inv, uint32_t id) {
    MO* list = nullptr;
    if (!call(inv, "findItems", {arg_u32(id), arg_bool(false), arg_bool(false)}, &list) || !is_managed(list)) return nullptr;
    int32_t count = 0;
    if (!call(list, "get_Count", {}, nullptr, &count, sizeof count) || count <= 0) return nullptr;
    MO* item = nullptr;
    if (!call(list, "get_Item", {arg_i32(0)}, &item) || !is_managed(item)) return nullptr;
    return as_item_core(item);
}

MO* weapon_change() { return player_part("get_playerWeaponChange"); }

// 2026-12-17 (b265, Tefa: "i do need ammo as well though to tune the mag insert, is there a way to spawn one box of ammo
// with each gun that is summoned?"): with each gun the picker summons, a box of ITS OWN rounds goes into the case, made
// the way the gun itself is (createItemCore + addItem). One box = AMMO_BOX_MAGS magazines' worth, given only while the
// case holds less than that of those rounds (so clicking a gun again does not fill the case with boxes).
constexpr int AMMO_BOX_MAGS = 2;
void give_ammo_box(MO* inv, MO* gun, const char* name) {
    uint32_t bullet = 0;
    int mag = 0, have = 0;
    MO* work = nullptr;
    if (!call(gun, "getBulletItemID", {}, nullptr, &bullet, sizeof bullet) || bullet == 0) {
        LOGI("%s gunpick: %s: no bullet item of its own (a melee weapon or a launcher read differently): no ammo box", TAG, name);
        return;
    }
    if (call(gun, "get_work", {}, &work) && is_managed(work)) call(work, "getMaxIncludeStackSize", {}, nullptr, &mag, sizeof mag);
    if (mag <= 0) call(gun, "getMaxIncludeStackSize", {}, nullptr, &mag, sizeof mag);
    const int box = std::max(1, mag) * AMMO_BOX_MAGS;
    if (call(inv, "getTotalStackSize", {arg_u32(bullet), arg_bool(false), arg_bool(false)}, nullptr, &have, sizeof have) && have >= box) {
        LOGI("%s gunpick: %s: the case holds %d of its rounds already (a box is %d): no box given", TAG, name, have, box);
        return;
    }
    int in_box = -1;
    const ammo::Added how = ammo::add_rounds(bullet, box, &in_box);
    if (how == ammo::Added::NOT_MADE) {
        LOGW("%s gunpick: %s: its ammo box (item %u) could not be made: none given", TAG, name, bullet);
        return;
    }
    if (how == ammo::Added::REFUSED) {
        LOGW("%s gunpick: %s: its ammo box was made but the case would not take it (full?)", TAG, name);
        return;
    }
    int after = -1;
    call(inv, "getTotalStackSize", {arg_u32(bullet), arg_bool(false), arg_bool(false)}, nullptr, &after, sizeof after);
    LOGI("%s gunpick: %s: an ammo box given (item %u, %d rounds asked, the box says %d; the case now holds %d, had %d)", TAG, name, bullet, box, in_box, after, have);
}

// made by the request gate (RULE 5, gate.h): on the main thread, at UpdateBehavior pre, never without a player
void give_and_equip(uint32_t id) {
    const char* name = name_of(id);
    MO* im = inventory_manager();
    MO* inv = active_inventory();
    if (im == nullptr || inv == nullptr) { LOGW("%s gunpick: gun %u (%s): no inventory (not in play?): nothing done", TAG, id, name); return; }
    const int had = has(inv, id);
    if (had < 0) { LOGW("%s gunpick: gun %u (%s): the case could not be asked (hasItem): nothing done", TAG, id, name); return; }
    if (had == 0) {
        MO* core = nullptr;
        MO* work = nullptr;
        if (!call(im, "createItemCore(System.UInt32, System.Int32, System.UInt32, System.Int32)", {arg_u32(id), arg_i32(1), arg_u32(0), arg_i32(0)}, &core) ||
            !is_managed(core) || !call(core, "get_work", {}, &work) || !is_managed(work)) {
            LOGW("%s gunpick: gun %u (%s): the item could not be made (createItemCore / get_work): nothing done", TAG, id, name);
            return;
        }
        if (!call(inv, "addItem(app.ItemCore.InstanceWork, System.Boolean, System.Boolean, System.Boolean)", {work, arg_bool(false), arg_bool(false), arg_bool(false)})) {
            LOGW("%s gunpick: gun %u (%s): made, but the case would not take it (addItem): nothing done", TAG, id, name);
            return;
        }
        LOGI("%s gunpick: gun %u (%s): given (it was not in the case)", TAG, id, name);
        g_owned_at = -1000.0f;   // the "guns" list is looked at again at the next frame()
    } else {
        LOGI("%s gunpick: gun %u (%s): had it", TAG, id, name);
    }
    MO* item = item_core(inv, id);
    if (item == nullptr) { LOGW("%s gunpick: gun %u (%s): not found in the case after all (findItems): nothing asked", TAG, id, name); return; }
    give_ammo_box(inv, item, name);
    char who[64];
    std::snprintf(who, sizeof who, "gun %u (%s)", id, name);
    equip_item(item, who);
}
} // namespace

// called through REFramework's checked invoke; false when missing or it threw. The result's pointer in *ptr, its first
// bytes in out.
bool call(MO* o, const char* name, std::vector<void*> args, MO** ptr, void* out, size_t size) {
    API::Method* m = method(o, name, (uint32_t)args.size());
    if (m == nullptr) return false;
    auto r = m->invoke(o, args);
    if (r.exception_thrown) return false;
    if (ptr != nullptr) *ptr = (MO*)r.ptr;
    if (out != nullptr && size <= r.bytes.size()) std::memcpy(out, r.bytes.data(), size);
    return true;
}

MO* active_inventory() { return inventory_of_game(); }
bool player_set_up() {
    MO* player = ready::now().player;
    if (!is_managed(player)) return false;
    for (const char* t : {"app.PlayerUpdaterFPS", "app.PlayerUpdaterPl2001FPS"}) {
        MO* up = component(player, t);
        if (up == nullptr) continue;
        const void* done = field_data(up, "<isSetupFinished>k__BackingField");
        return done == nullptr || *(const bool*)done;   // (no such field: as before)
    }
    return false;
}
MO* player_part(const char* getter) {
    MO* player = ready::now().player;
    if (!is_managed(player)) return nullptr;
    for (const char* t : {"app.PlayerUpdaterFPS", "app.PlayerUpdaterPl2001FPS"}) {
        MO* up = component(player, t);
        MO* part = nullptr;
        if (up != nullptr && call(up, getter, {}, &part) && is_managed(part)) return part;
    }
    return nullptr;
}
MO* player_status() {
    MO* status = nullptr;
    MO* wc = weapon_change();
    return wc != nullptr && call(wc, "get_playerStatus", {}, &status) && is_managed(status) ? status : nullptr;
}
MO* item_in_case(uint32_t id) { MO* inv = inventory_of_game(); return inv != nullptr && id != 0 ? item_core(inv, id) : nullptr; }
const char* name_of_item(uint32_t id) { return name_of(id); }

MO* as_item_core(MO* item) {
    if (!is_managed(item)) return nullptr;
    auto* td = item->get_type_definition();
    if (td != nullptr && td->is_derived_from("app.ItemCore")) return item;
    MO* inner = field_obj(item, "<Item>k__BackingField");
    if (inner == nullptr) inner = field_obj(item, "Item");
    return inner != nullptr ? inner : item;
}

bool equip_item(MO* item, const char* who) {
    MO* wc = weapon_change();
    if (wc == nullptr) { LOGW("%s gunpick: %s: no player or no weapon change part (PlayerUpdaterFPS): nothing asked", TAG, who); return false; }
    medhand::leave();                      // 2026-12-29 (F-728): the med bottle leaves the hand first
    if (!call(wc, "set_RequestedItem", {item})) { LOGW("%s gunpick: %s: set_RequestedItem refused", TAG, who); return false; }
    const bool equip = call(wc, "equipWeapon", {item, arg_bool(true)});
    LOGI("%s gunpick: %s: asked the weapon change for it (%s, equipWeapon %s)", TAG, who, type_name(item).c_str(), equip ? "called" : "missing or threw");
    return true;
}

// RE8-220 (2026-12-22): the gun in hand put away, by the game's own call. Tried live one call at a time on the pretend
// headset [measured, n=4]: removeWeapon(true) and removeWeapon(false) leave the gun in the hand; removeWeaponWithNoAction()
// alone empties the hand with nothing left drawn, and the gun comes back by equip_item() each time.
bool put_away(const char* who) {
    MO* wc = weapon_change();
    if (wc == nullptr) { LOGW("%s gunpick: %s: no weapon change part: nothing put away", TAG, who); return false; }
    const bool ok = call(wc, "removeWeaponWithNoAction", {});
    LOGI("%s gunpick: %s: the gun in hand put away (removeWeaponWithNoAction %s)", TAG, who, ok ? "called" : "missing or threw");
    return ok;
}

bool pick(const std::string& id_text) {
    if (switches::off("gunpick")) { LOGI("%s gunpick: switched off in off.txt: \"gun:%s\" not done", TAG, id_text.c_str()); return false; }
    char* end = nullptr;
    errno = 0;
    const unsigned long n = std::strtoul(id_text.c_str(), &end, 10);
    if (id_text.empty() || end == nullptr || *end != 0 || errno != 0 || n == 0 || n > 0xFFFFFFFFul) {
        LOGW("%s gunpick: \"gun:%s\" is not an item id", TAG, id_text.c_str());
        return false;
    }
    const uint32_t id = (uint32_t)n;
    gate::ask(gate::Kind::GunPick, [id]() { give_and_equip(id); });
    LOGI("%s gunpick: gun %u (%s): asked of the request gate", TAG, id, name_of(id));
    return true;
}

void frame() {
    if (switches::off("gunpick")) return;
    const float now = now_s();
    if (now - g_owned_at < OWNED_EVERY_S) return;
    g_owned_at = now;
    MO* inv = active_inventory();
    g_owned_ok = inv != nullptr;
    g_owned.clear();
    if (!g_owned_ok) return;
    for (const auto& k : KNOWN)
        if (has(inv, k.item) == 1) g_owned.push_back(k.item);
}

std::string state_json() {
    std::string out = ",\"guns\":";
    if (!g_owned_ok) return out + "null";
    out += "[";
    char one[16];
    for (size_t i = 0; i < g_owned.size(); ++i) {
        std::snprintf(one, sizeof one, "%s%u", i == 0 ? "" : ",", g_owned[i]);
        out += one;
    }
    return out + "]";
}

} // namespace vr8::gunpick
