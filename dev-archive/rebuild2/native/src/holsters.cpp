// holsters.cpp -- see holsters.h
#define _CRT_SECURE_NO_WARNINGS   // plain C file calls, as gamevalues.cpp
#include "holsters.h"

#include "bridge.h"
#include "gateload.h"
#include "gate.h"
#include "gun.h"
#include "gunpick.h"
#include "leftgrip.h"
#include "paths.h"
#include "pool.h"
#include "puppet.h"
#include "ready.h"
#include "switches.h"

#include <cmath>
#include <cstdio>
#include <cstring>

namespace vr8::holsters {

namespace {
float g_cm[SPOTS][4] = {};                 // right, up, forward, size (cm) as last read
bool g_read_ok = false;
float g_read_at = -1000.0f;
int g_in = -1;                             // the spot the right controller is in, -1 = none
float g_in_d = -1.0f;                      // its distance from that spot's middle (m)
// the game's melee weapons by their number, asked of the game (createItemCore -> app.WeaponMeleeCore) [measured 2026-12-25];
// ri3044 and ri3058, ri3096, ri3118 are app.WeaponThrowableCore: a bomb or a mine
constexpr const char* MELEE[] = {"ri3022", "ri3034", "ri3112", "ri3123"};
bool is_melee(const std::string& id) {
    for (const char* m : MELEE) if (id.rfind(m, 0) == 0) return true;
    return false;
}
// the throwables: the item's number and its object's name, asked of the game the same way [measured 2026-12-25]
struct Throwable { uint32_t id; const char* name; };
constexpr Throwable THROWABLE[] = {{1042576120u, "ri3044"}, {1131327709u, "ri3058"}, {3652020516u, "ri3096"}, {1617108900u, "ri3118"}};
uint32_t throwable_in_hand() {   // its number, 0 = none: the gun reader finds no gun core on a throwable
    const auto& g = gun::now();
    if (g.transform == nullptr || g.core != nullptr) return 0;
    for (const auto& t : THROWABLE) if (g.id.rfind(t.name, 0) == 0) return t.id;
    return 0;
}
bool g_aim_back = false;                   // the right grip is not the game's aim now (holsters.h, aim_back)
bool g_rg_was = false;                     // the right grip last frame (step B: a press is its edge)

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
    // RE8-220: any weapon of the slot comes out (the knife too, as b178), not only guns
    if (td == nullptr || !td->is_derived_from("app.WeaponCore")) {
        if (who) LOGI("%s holsters: %s %s: quick slot %s holds %s, not a weapon: nothing done", TAG, who, sp.key, sp.slot, type_name(item).c_str());
        return nullptr;
    }
    return item;
}

// made by the request gate (RULE 5): the gun of spot s's quick slot, drawn. `who`: what asked ("RG in", "the tablet of")
void draw_from(int s, const char* who) {
    const Spot& sp = TABLE[s];
    const uint32_t bomb = throwable_in_hand();
    g_aim_back = bomb != 0;   // a gun drawn with the grip kept shut aims as ever; a throwable must not see this press
    MO* item = slot_item(s, who);
    if (item == nullptr) return;
    auto* td = item->get_type_definition();
    const uint32_t id = item_id(item), in_hand = bomb != 0 ? bomb : item_id(gun::now().core);
    if (td->is_derived_from("app.WeaponThrowableCore")) g_aim_back = true;
    // the knife: the gun reader has its transform but no gun core, so its number cannot be matched; a melee weapon in hand
    // and a melee weapon in this slot count as the same one (Village's slots hold one knife) [measured 2026-12-22]
    // DC-006 (2026-12-24): "a weapon with no gun core" is a pipe bomb or a mine too: it went away and no knife came. Now the
    // thing in hand must be a melee weapon by its number
    const std::string& held = gun::now().id;
    const bool melee_back = !td->is_derived_from("app.WeaponGunCore") && gun::now().transform != nullptr && gun::now().core == nullptr
                            && is_melee(held);
    if (item == gun::now().core || (id != 0 && id == in_hand) || melee_back) {
        // RE8-220 step C: RG in the spot of the gun in hand puts it back there
        char back[128];
        std::snprintf(back, sizeof back, "holsters: %s %s with its own gun in hand (%u, %s)", who, sp.key, id, gunpick::name_of_item(id));
        gunpick::put_away(back);
        return;
    }
    char say[160];
    std::snprintf(say, sizeof say, "holsters: %s %s: quick slot %s holds gun %u (%s; in hand %u)", who, sp.key, sp.slot, id, gunpick::name_of_item(id), in_hand);
    gunpick::equip_item(item, say);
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
    float v[SPOTS][4];
    for (int s = 0; s < SPOTS; ++s) { v[s][0] = TABLE[s].right_cm; v[s][1] = TABLE[s].up_cm; v[s][2] = TABLE[s].fwd_cm; v[s][3] = TABLE[s].size_cm; }
    if (FILE* in = _wfopen(paths::data(FILE_NAME).c_str(), L"r"); in != nullptr) {
        bool ok = true;
        for (int s = 0; s < SPOTS && ok; ++s)
            for (int a = 0; a < 4 && ok; ++a) {
                float x = 0.0f;
                if (std::fscanf(in, "%f", &x) != 1 || !std::isfinite(x)) { ok = false; break; }
                v[s][a] = x;
            }
        std::fclose(in);
    }
    bool changed = !g_read_ok;
    for (int s = 0; s < SPOTS; ++s) {
        const float c[4] = {clampf(v[s][0], RIGHT_LO, RIGHT_HI), clampf(v[s][1], UP_LO, UP_HI), clampf(v[s][2], FWD_LO, FWD_HI), clampf(v[s][3], SIZE_LO, SIZE_HI)};
        for (int a = 0; a < 4; ++a) if (c[a] != g_cm[s][a]) { changed = true; g_cm[s][a] = c[a]; }
    }
    g_read_ok = true;
    if (changed)
        for (int s = 0; s < SPOTS; ++s)
            LOGI("%s holsters: %s (quick slot %s): %.0f cm right, %.0f up, %.0f forward of the head, %.0f cm big", TAG, TABLE[s].key, TABLE[s].slot,
                 g_cm[s][0], g_cm[s][1], g_cm[s][2], g_cm[s][3]);
}

bool spot_room(int s, Vec3& room) { return body_spot(g_cm[s][0] * 0.01f, g_cm[s][1] * 0.01f, g_cm[s][2] * 0.01f, room); }
} // namespace

bool body_spot(float right_m, float up_m, float fwd_m, Vec3& room) {
    Vec3 hmd{bridge::read_at(bridge::S_HMD_AT, 0), bridge::read_at(bridge::S_HMD_AT, 1), bridge::read_at(bridge::S_HMD_AT, 2)};
    Quat hq = qnorm({bridge::read_at(bridge::S_HMD_TURN, 0), bridge::read_at(bridge::S_HMD_TURN, 1), bridge::read_at(bridge::S_HMD_TURN, 2), bridge::read_at(bridge::S_HMD_TURN, 3)});
    // RE8-155 (2026-12-14, Tefa: "is there a way for me to fly around, so the xr simulator and the EVP app think that the
    // headset is still on Ethan's shoulders? ... the ammo pouch follows the HMD position ... i can't set the shoulder holsters
    // and the ammo pouch reliably"; moved here from reload.cpp's pouch_room 2026-12-17): while the app's fly switch is on, the
    // head the spots hang from is held where it was when flying began (the body does not follow a flying head either;
    // puppet.py holds the hands the same way)
    static bool held = false;
    static Vec3 held_at{};
    static Quat held_q{0, 0, 0, 1};
    if (puppet::fly()) {
        if (!held && std::isfinite(hmd.x)) { held = true; held_at = hmd; held_q = hq; }
        if (held) { hmd = held_at; hq = held_q; }
    } else {
        held = false;
    }
    Vec3 f = rotate(hq, Vec3{0, 0, -1});
    f.y = 0.0f;
    const float len = std::sqrt(f.x * f.x + f.z * f.z);
    f = len < 1e-4f ? Vec3{0, 0, -1} : scaled(f, 1.0f / len);
    const Vec3 right{-f.z, 0, f.x};
    room = hmd + scaled(right, right_m) + Vec3{0, up_m, 0} + scaled(f, fwd_m);
    return std::isfinite(room.x);
}

void frame() {
    if (switches::off("holsters")) { g_in = -1; g_aim_back = false; return; }
    read_file();
    const int was = g_in;
    g_in_d = -1.0f;
    const Vec3 hand{bridge::read_at(bridge::S_RIGHT_AT, 0), bridge::read_at(bridge::S_RIGHT_AT, 1), bridge::read_at(bridge::S_RIGHT_AT, 2)};
    if (!bridge::live() || bridge::flag(bridge::S_RIGHT_ASLEEP) || !std::isfinite(hand.x)) { g_in = -1; }
    else {
        int best = -1;
        float best_d = 1e9f;
        for (int s = 0; s < SPOTS; ++s) {
            Vec3 c{};
            if (!spot_room(s, c)) continue;
            const float d = length(hand - c), r = g_cm[s][3] * 0.01f;
            const bool inside = s == g_in ? d < r * LEAVE_K : d < r;   // in under its size, out past LEAVE_K sizes (no flicker)
            if (inside && d < best_d) { best = s; best_d = d; }
        }
        g_in = best;
        g_in_d = best >= 0 ? best_d : -1.0f;
    }
    // step B: the right grip's PRESS in a spot (a level held into a spot does nothing: an edge, as the pouch's LG press)
    const bool rg = bridge::flag(bridge::S_R_GRIP);
    // DC-005 (2026-12-25): not in a film and not behind one of the game's screens
    // 2026-12-25 (RE8-224): nor while the right hand loads the Wolfsbane: its RG at the hip takes rounds
    const bool here = g_in >= 0 && !bridge::flag(bridge::S_CUTSCENE) && !ready::now().screen_open && !gateload::active();
    if (!rg) g_aim_back = here;   // before the press: the script hands the grip over a frame before this part sees it
    if (rg && !g_rg_was && here) {
        const int s = g_in;
        bridge::pulse(1, 0.6f);   // RE8-221
        LOGI("%s holsters: RG pressed in the %s holster: asked of the request gate", TAG, TABLE[s].key);
        gate::ask(gate::Kind::GunPick, [s]() { draw_from(s, "RG in"); });
    }
    g_rg_was = rg;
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
    char text[96];
    std::snprintf(text, sizeof text, ",\"holsters\":{\"in\":\"%s\",\"cm\":%.1f}", g_in >= 0 ? TABLE[g_in].key : "", g_in_d >= 0.0f ? g_in_d * 100.0f : -1.0f);
    return text;
}

} // namespace vr8::holsters
