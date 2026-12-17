// holsters.cpp -- see holsters.h
#define _CRT_SECURE_NO_WARNINGS   // plain C file calls, as gamevalues.cpp
#include "holsters.h"
#include <windows.h>   // IsBadReadPtr (the quick slot number one pointer in)

#include "bridge.h"
#include "gate.h"
#include "gun.h"
#include "gunpick.h"
#include "leftgrip.h"
#include "paths.h"
#include "pool.h"
#include "puppet.h"
#include "switches.h"

#include <cmath>
#include <cstdio>

namespace vr8::holsters {

namespace {
float g_cm[SPOTS][4] = {};                 // right, up, forward, size (cm) as last read
bool g_read_ok = false;
float g_read_at = -1000.0f;
int g_in = -1;                             // the spot the right controller is in, -1 = none
float g_in_d = -1.0f;                      // its distance from that spot's middle (m)
bool g_rg_was = false;                     // the right grip last frame (step B: a press is its edge)

// the game's number for a quick slot by its name ("Up" ...): a static field of the slot enum, looked up once
int slot_number(const char* name) {
    for (const char* type : {"app.InventoryManager.QuickEquipSlotNo", "app.QuickSlotName"}) {
        auto* td = API::get()->tdb()->find_type(type);
        auto* f = td != nullptr ? td->find_field(name) : nullptr;
        // 2026-12-17 (b254 on the simulator: "the quick slot enum was not found" for all four): an enum's names are LITERAL
        // fields with no storage, so get_data_raw gives nothing; their number is the field's init data (Lua's get_data(nil)).
        void* data = f == nullptr ? nullptr : f->is_literal() ? f->get_init_data() : f->get_data_raw(nullptr);
        if (data == nullptr) continue;
        int32_t v = *(const int32_t*)data;
        // b255 / b256 read numbers like 875256512 / -1003791616 (addresses, 32 apart per name): the storage holds a pointer.
        // A quick slot is a small number, so the int one pointer further in is taken when it is one; else this type is no use.
        if (v < 0 || v > 64) {
            const int32_t* inner = *(const int32_t* const*)data;
            if (inner != nullptr && !IsBadReadPtr(inner, sizeof(int32_t)) && *inner >= 0 && *inner <= 64) v = *inner;
            else { LOGI("%s holsters: quick slot %s in %s reads %d, no small number one pointer in either", TAG, name, type, v); continue; }
        }
        LOGI("%s holsters: quick slot %s is number %d (%s)", TAG, name, v, type);
        return v;
    }
    return -1;
}

// made by the request gate (RULE 5): the gun of spot s's quick slot, drawn
void draw_from(int s) {
    const Spot& sp = TABLE[s];
    const int slot = slot_number(sp.slot);
    MO* inv = gunpick::active_inventory();
    static bool probed = false;
    if (slot < 0 && inv != nullptr && !probed) {   // which number is which slot: what the game hands back for 0..7, once
        probed = true;
        for (int n = 0; n < 8; ++n) {
            MO* g = nullptr;
            const bool ok = gunpick::call(inv, "getItemFromQuickSlot", {(void*)(intptr_t)n, (void*)(uintptr_t)0}, &g);
            LOGI("%s holsters: getItemFromQuickSlot(%d) %s %s", TAG, n, ok ? "gives" : "failed:", ok && is_managed(g) ? type_name(gunpick::as_item_core(g)).c_str() : "nothing");
        }
    }
    if (slot < 0 || inv == nullptr) { LOGW("%s holsters: RG in %s: %s: nothing done", TAG, sp.key, slot < 0 ? "the quick slot enum was not found" : "no inventory"); return; }
    MO* got = nullptr;
    if (!gunpick::call(inv, "getItemFromQuickSlot", {(void*)(intptr_t)slot, (void*)(uintptr_t)0}, &got) || !is_managed(got)) {
        LOGI("%s holsters: RG in %s: quick slot %s (%d) is empty: nothing done", TAG, sp.key, sp.slot, slot);
        return;
    }
    MO* item = gunpick::as_item_core(got);
    auto* td = item != nullptr ? item->get_type_definition() : nullptr;
    if (td == nullptr || !td->is_derived_from("app.WeaponGunCore")) {
        LOGI("%s holsters: RG in %s: quick slot %s holds %s, not a gun: nothing done", TAG, sp.key, sp.slot, type_name(item).c_str());
        return;
    }
    if (item == gun::now().core) {   // [inferred] the case's item and the gun in hand's core are one object (b252's log: app.WeaponGunCore)
        LOGI("%s holsters: RG in %s: quick slot %s's gun is in the hand already (putting it away is step C): nothing done", TAG, sp.key, sp.slot);
        return;
    }
    char who[96];
    std::snprintf(who, sizeof who, "holsters: RG in %s: quick slot %s holds %s", sp.key, sp.slot, type_name(item).c_str());
    gunpick::equip_item(item, who);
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
    if (switches::off("holsters")) { g_in = -1; return; }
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
    if (rg && !g_rg_was && g_in >= 0) {
        const int s = g_in;
        LOGI("%s holsters: RG pressed in the %s holster: asked of the request gate", TAG, TABLE[s].key);
        gate::ask(gate::Kind::GunPick, [s]() { draw_from(s); });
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
