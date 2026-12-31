// holsters.cpp -- see holsters.h
#define _CRT_SECURE_NO_WARNINGS   // plain C file calls, as gamevalues.cpp
#include "holsters.h"

#include "backspots.h"
#include "bridge.h"
#include "gateload.h"
#include "gate.h"
#include "gun.h"
#include "gunpick.h"
#include "medhand.h"
#include "holstermath.h"
#include "leftgrip.h"
#include "paths.h"
#include "pool.h"
#include "puppet.h"
#include "ready.h"
#include "sides.h"
#include "reload.h"
#include "switches.h"
#include "things.h"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstring>

namespace vr8::holsters {

namespace {
using things::Thing;
float g_cm[SPOTS][4] = {};                 // right, up, forward, size (cm) as last read
bool g_read_ok = false;
float g_read_at = -1000.0f;
int g_in = -1;                             // the spot the right controller is in, -1 = none
float g_in_d = -1.0f;                      // its distance from that spot's middle (m)
// what the hand holds when it is no gun (the gun reader finds a transform and no gun core): one of thingslist.h's copies by its object's
// name, nullptr = a gun, nothing, or something else. The four melee weapons and four of the bombs were asked of the game (createItemCore)
// [measured 2026-12-25]; the mine and the other copies come from the files [measured in the files; that a mine in the hand reads so: not run]
const things::Copy* thing_in_hand() {
    const auto& g = gun::now();
    return g.transform == nullptr || g.core != nullptr ? nullptr : things::of_object(g.id.c_str());
}
uint32_t throwable_in_hand() {   // its number, 0 = none
    const things::Copy* c = thing_in_hand();
    return c != nullptr && things::throwable(c->thing) ? c->id : 0;
}
holstermath::Press g_press;                // the press under way (holstermath.h)
Thing g_second[SPOTS] = {Thing::NONE, Thing::NONE, Thing::NONE, Thing::NONE};   // second_items.txt
float g_second_at = -1000.0f;
int g_right_in = -1;                       // the right hand's spot of all six: 0..3 = TABLE, SPOTS.. = backspots.h's, -1 = none
Vec3 g_press_hand{};                       // the right controller when the press began (the log says how far it went)
bool g_aim_back = false;                   // the right grip is not the game's aim now (holsters.h, aim_back)

// THE QUICK SLOT, as the game names it (b258, 2026-12-17). b254-b257 handed getItemFromQuickSlot a plain number and the
// call threw every time [measured: "failed" for 0..7]. The game's own type list says why [inferred-static 2026-12-17,
// re8.exe's type database read off the file (tdb-read.py), the reader's note engine-research/inbox/2026-12-17-reader-quickslot-draw.md]:
//   app.Inventory.getItemFromQuickSlot(app.QuickSlotName.Value slot, System.Boolean isSafety) -> app.ItemCore
//   app.QuickSlotName.Value is a small CLASS (parent System.Object; fields V:Int32, H:UInt32), not a number;
//   app.QuickSlotName keeps one of them in each static field Up / Down / Right / Left (the "addresses 32 bytes apart" b255
//   read were these four objects), and has getValue(UInt32 hash) -> Value; the hashes are its constants UpHash ... .
// So the slot is that OBJECT: the static field's storage holds a pointer to it (route 1); else getValue(hash) (route 2).
// Andyalpa's script does route 1 (Lua's get_data(nil) hands back the object itself).
MO* slot_value(const char* name) {
    static MO* found[SPOTS] = {};
    static const char* names[SPOTS] = {};
    for (int i = 0; i < SPOTS; ++i) if (names[i] != nullptr && std::strcmp(names[i], name) == 0 && is_managed(found[i])) return found[i];
    auto* td = API::get()->tdb()->find_type("app.QuickSlotName");
    if (td == nullptr) { LOGW("%s holsters: app.QuickSlotName not found", TAG); return nullptr; }
    MO* v = nullptr;
    const char* how = "";
    if (auto* f = td->find_field(name); f != nullptr && f->is_static()) {
        void* data = f->get_data_raw(nullptr);
        MO* o = data != nullptr ? *(MO**)data : nullptr;
        if (is_managed(o)) { v = o; how = "its static field"; }
    }
    if (v == nullptr) {
        const uint32_t h = !std::strcmp(name, "Up") ? 2032792067u : !std::strcmp(name, "Down") ? 2311674127u
                         : !std::strcmp(name, "Right") ? 249966296u : 4093525667u;
        if (auto* m = td->find_method("getValue"); m != nullptr) {
            auto r = m->invoke(nullptr, {(void*)(uintptr_t)h});
            if (!r.exception_thrown && is_managed((MO*)r.ptr)) { v = (MO*)r.ptr; how = "getValue(hash)"; }
        }
    }
    if (v == nullptr) { LOGW("%s holsters: quick slot %s: no app.QuickSlotName.Value by either way", TAG, name); return nullptr; }
    int32_t number = -1;
    gunpick::call(v, "get_value", {}, nullptr, &number, sizeof number);
    LOGI("%s holsters: quick slot %s is the game's slot object (by %s), its number %d", TAG, name, how, number);
    for (int i = 0; i < SPOTS; ++i) if (names[i] == nullptr || std::strcmp(names[i], name) == 0) { names[i] = name; found[i] = v; break; }
    return v;
}

// an item's number (app.ItemCore -> get_work -> get_itemID) [inferred-static 2026-12-17, tdb-read.py: InstanceWork.ItemID
// +0x2c, get_itemID]; 0 when it cannot be read. b259 [measured]: the slot's item and the gun in hand's core are NOT one
// object (RG at the hip with the hip's gun already in hand asked the weapon change again), so they are matched by number.
uint32_t item_id(MO* core) {
    MO* work = nullptr;
    uint32_t id = 0;
    if (!is_managed(core) || !gunpick::call(core, "get_work", {}, &work) || !is_managed(work)) return 0;
    gunpick::call(work, "get_itemID", {}, nullptr, &id, sizeof id);
    return id;
}

// what spot s's quick slot holds, as the weapon itself; nullptr = no weapon there. `who` set: a line in the log says why not
MO* slot_item(int s, const char* who) {
    const Spot& sp = TABLE[s];
    MO* slot = slot_value(sp.slot);
    MO* inv = gunpick::active_inventory();
    if (slot == nullptr || inv == nullptr) {
        if (who) LOGW("%s holsters: %s %s: %s: nothing done", TAG, who, sp.key, slot == nullptr ? "the quick slot was not found" : "no inventory");
        return nullptr;
    }
    MO* got = nullptr;
    if (!gunpick::call(inv, "getItemFromQuickSlot", {(void*)slot, (void*)(uintptr_t)0}, &got)) {
        if (who) LOGW("%s holsters: %s %s: getItemFromQuickSlot(%s) FAILED: nothing done", TAG, who, sp.key, sp.slot);
        return nullptr;
    }
    if (!is_managed(got)) {
        if (who) LOGI("%s holsters: %s %s: quick slot %s is empty: nothing done", TAG, who, sp.key, sp.slot);
        return nullptr;
    }
    MO* item = gunpick::as_item_core(got);
    auto* td = item != nullptr ? item->get_type_definition() : nullptr;
    if (td == nullptr || !td->is_derived_from("app.WeaponCore")) {
        if (who) LOGI("%s holsters: %s %s: quick slot %s holds %s, not a weapon: nothing done", TAG, who, sp.key, sp.slot, type_name(item).c_str());
        return nullptr;
    }
    // RE8-275 (2026-12-26, Tefa: "remove knife from being able to go to the main weapons selection ... no option to equip the bomb,
    // mine or knife"): the short grip is always a gun. A slot the game (or the case) filled with the knife, a mine or a bomb counts as
    // empty here: those come by the long grip and by their own cards. The game's slot itself is left alone. Switch "gunsonly".
    if (const Thing t = things::of_item(item_id(item)); t != Thing::NONE && !switches::off("gunsonly")) {
        if (who) LOGI("%s holsters: %s %s: quick slot %s holds the %s, no gun: counted as empty (it comes by the long grip and its card)", TAG, who, sp.key, sp.slot, things::name(t));
        return nullptr;
    }
    return item;
}

// is this item of the case what the hand holds. Guns and throwables by their number. The knife: the gun reader has its transform but no gun
// core, so its number cannot be matched; a melee weapon in hand and a melee item count as the same one (Village's slots hold one knife)
// [measured 2026-12-22]. DC-006 (2026-12-24): the thing in hand must be a melee weapon by its name (a bomb has no gun core either);
// 2026-12-25 (RE8-270): and the item must be one too: with the knife in hand a bomb's spot put the knife away instead of giving the bomb.
bool in_hand(MO* item) {
    auto* td = is_managed(item) ? item->get_type_definition() : nullptr;
    if (td == nullptr || gun::now().spare) return false;   // (the spare in the left hand is not in this one)
    if (item == gun::now().core) return true;
    const things::Copy* thing = thing_in_hand();
    if (thing != nullptr && thing->thing == Thing::KNIFE) return td->is_derived_from("app.WeaponMeleeCore");
    const uint32_t id = item_id(item);
    return id != 0 && id == (thing != nullptr ? thing->id : item_id(gun::now().core));
}

const char* say_item(uint32_t id) {   // a word for the log
    const Thing t = things::of_item(id);
    return t != Thing::NONE ? things::name(t) : gunpick::name_of_item(id);
}

// made by the request gate (RULE 5): this item in the hand, or put away when it is what the hand holds (RE8-220 step C)
void draw_item(MO* item, const char* from) {
    const uint32_t id = item_id(item), bomb = throwable_in_hand();
    if (item->get_type_definition()->is_derived_from("app.WeaponThrowableCore")) g_aim_back = true;
    char say[192];
    if (in_hand(item)) {
        std::snprintf(say, sizeof say, "holsters: %s with that in hand (%u, %s)", from, id, say_item(id));
        gunpick::put_away(say);
        return;
    }
    std::snprintf(say, sizeof say, "holsters: %s: %u (%s; in hand %u)", from, id, say_item(id), bomb != 0 ? bomb : item_id(gun::now().core));
    gunpick::equip_item(item, say);
}

// ... the weapon of spot s's quick slot. `who`: what asked ("RG in", "the tablet of")
void draw_from(int s, const char* who) {
    g_aim_back = throwable_in_hand() != 0;   // a gun drawn with the grip kept shut aims as ever; a throwable must not see this press
    MO* item = slot_item(s, who);
    if (item == nullptr) return;
    char from[96];
    std::snprintf(from, sizeof from, "%s %s, quick slot %s", who, TABLE[s].key, TABLE[s].slot);
    draw_item(item, from);
}

// ... a thing of thingslist.h, out of the case by its number
void draw_thing(Thing t, const std::string& who) {
    g_aim_back = throwable_in_hand() != 0;
    MO* item = things::in_case(t);
    if (item == nullptr) { LOGI("%s holsters: %s: no %s in the case: nothing drawn", TAG, who.c_str(), things::name(t)); return; }
    draw_item(item, who.c_str());
}
void ask_thing(Thing t, const std::string& who) {
    if (t == Thing::MED) { medhand::ask(who.c_str()); return; }   // into the hand, RT drinks it (medhand.h); it asks the gate itself
    gate::ask(gate::Kind::GunPick, [t, who]() { draw_thing(t, who); });
}

// what a press in spot s can mean, asked as it begins (reads only). One meaning = it counts at once
holstermath::Means means(int s) {
    using holstermath::Means;
    const Thing second = switches::off("seconditems") ? Thing::NONE : g_second[s];
    if (second == Thing::NONE) return Means::ONLY_MAIN;
    MO* main = slot_item(s, nullptr);
    if (main != nullptr && things::of_item(item_id(main)) == second) return Means::ONLY_MAIN;   // only with "gunsonly" off: the slot holds the second thing itself
    MO* other = second != Thing::MED ? things::in_case(second) : nullptr;
    // RE8-270 b (2026-12-26): with the second thing in hand a short press swaps for the spot's gun, the long one puts it away
    if (switches::off("swappress")) return main != nullptr && in_hand(main) ? Means::ONLY_MAIN : other != nullptr && in_hand(other) ? Means::ONLY_SECOND : Means::TWO;
    return holstermath::means_of(true, main != nullptr, main != nullptr && in_hand(main), other != nullptr && in_hand(other), other != nullptr && !switches::off("holdswap"));
}

Quat qnorm(Quat q) {
    const float n = std::sqrt(q.x * q.x + q.y * q.y + q.z * q.z + q.w * q.w);
    return n > 1e-6f ? Quat{q.x / n, q.y / n, q.z / n, q.w / n} : Quat{0, 0, 0, 1};
}
Vec3 scaled(Vec3 v, float k) { return {v.x * k, v.y * k, v.z * k}; }
float clampf(float v, float lo, float hi) { return v < lo ? lo : v > hi ? hi : v; }

void read_file() {
    const float now = now_s();
    if (now - g_read_at < FILE_EVERY_S) return;
    g_read_at = now;
    const bool changed = read_places(FILE_NAME, TABLE, SPOTS, g_cm) || !g_read_ok;
    g_read_ok = true;
    if (changed)
        for (int s = 0; s < SPOTS; ++s)
            LOGI("%s holsters: %s (quick slot %s): %.0f cm right, %.0f up, %.0f forward of the head, %.0f cm big", TAG, TABLE[s].key, TABLE[s].slot,
                 g_cm[s][0], g_cm[s][1], g_cm[s][2], g_cm[s][3]);
}

// second_items.txt: "<spot> <thing>" a line, # = a remark. Any order; a spot not named has no second thing; the left hip never has one
void read_second() {
    const float now = now_s();
    if (now - g_second_at < FILE_EVERY_S) return;
    const bool first = g_second_at < 0.0f;
    g_second_at = now;
    Thing v[SPOTS] = {Thing::NONE, Thing::NONE, Thing::NONE, Thing::NONE};
    std::string wrong;
    if (FILE* in = _wfopen(paths::data(SECOND_FILE).c_str(), L"r"); in != nullptr) {
        char line[160], key[48], word[48];
        while (std::fgets(line, sizeof line, in) != nullptr) {
            if (char* c = std::strchr(line, '#'); c != nullptr) *c = 0;
            const int n = std::sscanf(line, "%47s %47s", key, word);
            if (n < 1) continue;
            int s = 0;
            while (s < SPOTS && std::strcmp(TABLE[s].key, key) != 0) ++s;
            Thing t = Thing::NONE;
            if (n == 2 && s < SPOTS && things::by_name(word, t) && (s != LEFT_HIP || t == Thing::NONE)) v[s] = t;
            else wrong += std::string(wrong.empty() ? "" : ", ") + key + (n == 2 ? std::string(" ") + word : "");
        }
        std::fclose(in);
    }
    static std::string wrong_told;
    if (wrong != wrong_told) { wrong_told = wrong; if (!wrong.empty()) LOGW("%s holsters: second_items.txt: not understood, left out: %s", TAG, wrong.c_str()); }
    if (!first && std::equal(v, v + SPOTS, g_second)) return;
    std::copy(v, v + SPOTS, g_second);
    for (int s = 0; s < SPOTS; ++s) LOGI("%s holsters: %s: RG held %.2f s = %s", TAG, TABLE[s].key, holstermath::HOLD_S, g_second[s] == Thing::NONE ? "nothing of its own (one meaning)" : things::name(g_second[s]));
}

bool spot_room(int s, Vec3& room) { return body_spot(sides::body_side(g_cm[s][0] * 0.01f), g_cm[s][1] * 0.01f, g_cm[s][2] * 0.01f, room); }
} // namespace

bool read_places(const wchar_t* file, const Spot* table, int n, float (*cm)[4]) {
    FILE* in = _wfopen(paths::data(file).c_str(), L"r");
    bool ok = in != nullptr, changed = false;
    for (int s = 0; s < n; ++s) {
        const float lo[4] = {RIGHT_LO, UP_LO, FWD_LO, SIZE_LO}, hi[4] = {RIGHT_HI, UP_HI, FWD_HI, SIZE_HI};
        const float own[4] = {table[s].right_cm, table[s].up_cm, table[s].fwd_cm, table[s].size_cm};
        for (int a = 0; a < 4; ++a) {
            float x = 0.0f;
            ok = ok && std::fscanf(in, "%f", &x) == 1 && std::isfinite(x);
            const float v = clampf(ok ? x : own[a], lo[a], hi[a]);
            if (v != cm[s][a]) { cm[s][a] = v; changed = true; }
        }
    }
    if (in != nullptr) std::fclose(in);
    return changed;
}

bool body_spot(float right_m, float up_m, float fwd_m, Vec3& room) {
    Vec3 hmd{bridge::read_at(bridge::S_HMD_AT, 0), bridge::read_at(bridge::S_HMD_AT, 1), bridge::read_at(bridge::S_HMD_AT, 2)};
    Quat hq = qnorm({bridge::read_at(bridge::S_HMD_TURN, 0), bridge::read_at(bridge::S_HMD_TURN, 1), bridge::read_at(bridge::S_HMD_TURN, 2), bridge::read_at(bridge::S_HMD_TURN, 3)});
    // RE8-155 (2026-12-14, Tefa: "is there a way for me to fly around, so the xr simulator and the EVP app think that the
    // headset is still on Ethan's shoulders? ... the ammo pouch follows the HMD position ... i can't set the shoulder holsters
    // and the ammo pouch reliably"; moved here from reload.cpp's pouch_room 2026-12-17): while the app's fly switch is on, the
    // head the spots hang from is held where it was when flying began (the body does not follow a flying head either;
    // puppet.py holds the hands the same way)
    // F-693 (2026-12-26): kept only once the player is in play, and let go at a load (holstermath.h HeldHead)
    static holstermath::HeldHead head;
    static Vec3 held_at{};
    static Quat held_q{0, 0, 0, 1};
    const auto& player = ready::now();
    const bool was_held = head.held;
    bool take = false;
    if (head.step(puppet::fly(), player.hands_are_players, std::isfinite(hmd.x) && std::isfinite(hq.w), player.generation, switches::off("heldplay"), take)) {
        if (take) { held_at = hmd; held_q = hq; }
        hmd = held_at; hq = held_q;
    }
    if (head.held != was_held)
        LOGI("%s holsters: the app flies: the head the spots and the pouch hang from is %s", TAG, head.held ? "kept where it is now (the player is in play)" : "the headset's again");
    Vec3 f = rotate(hq, Vec3{0, 0, -1});
    f.y = 0.0f;
    const float len = std::sqrt(f.x * f.x + f.z * f.z);
    f = len < 1e-4f ? Vec3{0, 0, -1} : scaled(f, 1.0f / len);
    const Vec3 right{-f.z, 0, f.x};
    room = hmd + scaled(right, right_m) + Vec3{0, up_m, 0} + scaled(f, fwd_m);
    return std::isfinite(room.x);
}

void frame() {
    if (switches::off("holsters")) { g_in = g_right_in = -1; g_press = {}; g_aim_back = false; backspots::right_hand(-1); return; }
    read_file();
    read_second();
    const int was = g_in;
    const auto& side = sides::draw_hand();   // 2026-12-31 (RE8-274): the right hand; the left one of a left-handed person, whose spots are on the other side
    const Vec3 hand{bridge::read_at(side.at, 0), bridge::read_at(side.at, 1), bridge::read_at(side.at, 2)};
    const bool awake = bridge::live() && !bridge::flag(side.asleep) && std::isfinite(hand.x);
    constexpr int ALL = SPOTS + backspots::SPOTS;   // the four and the two on the back: the nearer middle has the hand
    float d[ALL], r[ALL];
    for (int i = 0; i < ALL; ++i) {
        Vec3 c{};
        bool there = awake;
        if (i < SPOTS) { there = there && spot_room(i, c); r[i] = g_cm[i][3] * 0.01f; }
        else { r[i] = 0.0f; there = there && side.right() && backspots::place(i - SPOTS, c, r[i]); }   // the two on the back stay where they are
        d[i] = there ? length(hand - c) : -1.0f;
    }
    g_right_in = holstermath::nearest(d, r, ALL, g_right_in, LEAVE_K);
    g_in = g_right_in < SPOTS ? g_right_in : -1;
    g_in_d = g_in >= 0 ? d[g_in] : -1.0f;
    // DC-005 (2026-12-25): not in a film and not behind one of the game's screens
    // 2026-12-25 (RE8-224): nor while the right hand loads the Wolfsbane: its RG at the hip takes rounds
    // 2026-12-30 (RE8-273): nor in the ammo pouch while the spare in the left hand waits for its magazine: the pouch and the left hip are one place,
    // and that hand's RG there takes the magazine. With a magazine in the spare the left hip is a holster as ever
    const bool pouch = gun::now().spare && reload::in_pouch() && !reload::mag_seated();
    const bool closed = !awake || bridge::flag(bridge::S_CUTSCENE) || ready::now().screen_open || gateload::active() || pouch;
    if (side.right()) backspots::right_hand(!closed && g_right_in >= SPOTS ? g_right_in - SPOTS : -1);
    else backspots::right_hand_alone(closed);
    // step B: the right grip's PRESS in a spot (a level held into a spot does nothing: an edge, as the pouch's LG press)
    const bool rg = bridge::flag(side.grip);
    if (!rg) g_aim_back = !closed && g_right_in >= 0;   // before the press: the script hands the grip over a frame before this part sees it
    // ... and it stays the holster's while a press waits for its meaning, until draw_item / draw_from says otherwise
    holstermath::Means can = holstermath::Means::TWO;
    if (g_press.begins(rg, g_in, closed)) {
        can = means(g_in);
        g_press_hand = hand;
        bridge::pulse(side.hand, 0.6f);   // RE8-221
    }
    const holstermath::Does does = g_press.step(rg, g_in, closed, can, now_s(), length(hand - g_press_hand));
    if (does != holstermath::Does::NOTHING) {
        const int s = g_press.spot;
        const bool second = does == holstermath::Does::SECOND, waited = g_press.held_s > 0.0f;
        char how[96] = "at the press: one meaning";
        if (waited) std::snprintf(how, sizeof how, "%s after %.2f s, the hand %.0f cm from where it was pressed",
                                  second ? "still held in the spot" : rg ? "pulled out of the spot" : "let go", g_press.held_s, length(hand - g_press_hand) * 100.0f);
        LOGI("%s holsters: RG in the %s holster, %s: %s: asked of the request gate", TAG, TABLE[s].key, how, second ? things::name(g_second[s]) : "its quick slot's weapon");
        if (second) {
            if (waited && things::in_case(g_second[s]) != nullptr) bridge::pulse(side.hand, 0.9f);   // it tripped; nothing there = nothing felt
            ask_thing(g_second[s], std::string("RG held in ") + TABLE[s].key);
        } else {
            gate::ask(gate::Kind::GunPick, [s]() { draw_from(s, "RG in"); });
        }
    }
    if (g_in != was) {
        static int told = 0;
        if (told++ < 200) {
            if (g_in >= 0) LOGI("%s holsters: the right hand is in the %s holster (%.0f cm from its middle, it is %.0f cm big)", TAG, TABLE[g_in].key, g_in_d * 100.0f, g_cm[g_in][3]);
            else LOGI("%s holsters: the right hand left the %s holster", TAG, TABLE[was].key);
        }
    }
}

uint32_t slot_weapon(int s) {
    MO* item = s >= 0 && s < SPOTS ? slot_item(s, nullptr) : nullptr;
    return item != nullptr ? item_id(item) : 0;
}
void take(int s) {
    if (s >= 0 && s < SPOTS) gate::ask(gate::Kind::GunPick, [s]() { draw_from(s, "the tablet of"); });
}
void take_thing(Thing t) { ask_thing(t, "its card"); }
bool aim_back() { return g_aim_back; }

void pose() {
    if (switches::off("holsters") || !g_read_ok) return;
    for (int s = 0; s < SPOTS; ++s) {
        if (!leftgrip::sphere_wanted(TABLE[s].key)) continue;
        Vec3 room{}, world{};
        if (spot_room(s, room) && leftgrip::room_to_world(room, world)) pool::ball(pool::HOLSTER_FIRST + s, world, g_cm[s][3] * 0.01f, pool::Colour::HOLSTER);
    }
}

std::string state_json() {
    char text[224];
    std::snprintf(text, sizeof text, ",\"holsters\":{\"in\":\"%s\",\"cm\":%.1f,\"waits\":%s,\"aim_back\":%s,\"second\":[\"%s\",\"%s\",\"%s\",\"%s\"]}", g_in >= 0 ? TABLE[g_in].key : "",
                  g_in_d >= 0.0f ? g_in_d * 100.0f : -1.0f, g_press.waits ? "true" : "false", g_aim_back ? "true" : "false",
                  things::name(g_second[0]), things::name(g_second[1]), things::name(g_second[2]), things::name(g_second[3]));
    return text + backspots::state_json();
}

} // namespace vr8::holsters
