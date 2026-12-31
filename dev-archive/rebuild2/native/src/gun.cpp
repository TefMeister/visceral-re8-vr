// gun.cpp -- see gun.h
#include "gun.h"

#include "bridge.h"
#include "handed.h"
#include "jointwriter.h"
#include "medhand.h"
#include "sides.h"
#include "spare.h"
#include "ready.h"

#include <cstring>
#include <set>

namespace vr8::gun {

namespace {
constexpr float LOOK_S = 0.25f;   // how often the gun is looked up again while a weapon is out (a swap)

using R = Reload;
using S = Shape;
using B = Breech;
// b178's weapons.cpp table (the ids and names are Andyalpa's; how each reloads is ours)
const Kind KINDS[] = {
    // id                  name                          reload  shape     rack   pump   bolt   breech
    {"ri3040_Inventory", "M1911",                      R::MAG,   S::PISTOL, true,  false, false, B::NONE},
    {"ri3046_Inventory", "LEMI",                       R::MAG,   S::PISTOL, true,  false, false, B::NONE},
    {"ri3047_Inventory", "V61 Custom",                 R::MAG,   S::PISTOL, true,  false, false, B::NONE},
    {"ri3050_Inventory", "S.T.A.K.E",                  R::MAG,   S::PISTOL, true,  false, false, B::NONE},
    {"ri3115_Inventory", "Rocket Pistol",              R::NONE,  S::PISTOL, false, false, false, B::NONE},
    {"ri3122_Inventory", "Samurai Edge - AW Model-01", R::MAG,   S::PISTOL, true,  false, false, B::NONE},
    {"ri3124_Inventory", "USM-AI",                     R::MAG,   S::PISTOL, true,  false, false, B::NONE},
    {"ri3135_Inventory", "LEMI - Shadows of Rose",     R::MAG,   S::PISTOL, true,  false, false, B::NONE},
    {"ri3081_Inventory", "LEMI - Mercenaries",         R::MAG,   S::PISTOL, true,  false, false, B::NONE},
    {"ri3082_Inventory", "M1911 - Mercenaries",        R::MAG,   S::PISTOL, true,  false, false, B::NONE},
    {"ri3083_Inventory", "V61 Custom - Mercenaries",   R::MAG,   S::PISTOL, true,  false, false, B::NONE},
    {"ri3130_Inventory", "USM-AI - Mercenaries",       R::MAG,   S::PISTOL, true,  false, false, B::NONE},
    {"ri3042_Inventory", "F2 Rifle",                   R::MAG,   S::LONG,   true,  false, true,  B::NONE},
    {"ri3087_Inventory", "F2 Rifle - Mercenaries",     R::MAG,   S::LONG,   true,  false, true,  B::NONE},
    {"ri3049_Inventory", "WCX",                        R::MAG,   S::LONG,   true,  false, false, B::NONE},
    {"ri3125_Inventory", "Dragoon",                    R::MAG,   S::LONG,   true,  false, false, B::NONE},
    {"ri3129_Inventory", "Dragoon - Mercenaries",      R::MAG,   S::LONG,   true,  false, false, B::NONE},
    {"ri3048_Inventory", "SYG-12",                     R::MAG,   S::LONG,   true,  false, false, B::NONE},
    {"ri3086_Inventory", "SYG-12 - Mercenaries",       R::MAG,   S::LONG,   true,  false, false, B::NONE},
    {"ri3021_Inventory", "W870 TAC",                   R::ROUND, S::LONG,   false, true,  false, B::NONE},
    {"ri3085_Inventory", "W870 TAC - Mercenaries",     R::ROUND, S::LONG,   false, true,  false, B::NONE},
    {"ri3036_Inventory", "M1897",                      R::ROUND, S::LONG,   false, true,  false, B::NONE},
    {"ri3084_Inventory", "M1897 - Mercenaries",        R::ROUND, S::LONG,   false, true,  false, B::NONE},
    {"ri3147_Inventory", "M1897 - Shadows of Rose",    R::ROUND, S::LONG,   false, true,  false, B::NONE},
    {"ri3023_Inventory", "GM 79",                      R::ROUND, S::LONG,   false, false, false, B::BREAK},
    {"ri3008_Inventory", "M1851 Wolfsbane",            R::ROUND, S::PISTOL, false, false, false, B::CYLINDER},
    {"ri3116_Inventory", "Handcannon PZ",              R::ROUND, S::PISTOL, false, false, false, B::CYLINDER},
    {"ri3022_Inventory", "Knife (melee)",              R::NONE,  S::PISTOL, false, false, false, B::NONE},
    {"ri3044_Inventory", "Throwable (ri3044)",         R::NONE,  S::PISTOL, false, false, false, B::NONE},
    {"ri3051_Inventory", "Throwable (mine, ri3051)",       R::NONE,  S::PISTOL, false, false, false, B::NONE},
    {"ri3095_Inventory", "Throwable (mine, ri3095)",       R::NONE,  S::PISTOL, false, false, false, B::NONE},
    {"ri3096_Inventory", "Throwable (pipe bomb, ri3096)",  R::NONE,  S::PISTOL, false, false, false, B::NONE},
    {"ri3149_Inventory", "Throwable (pipe bomb, ri3149)",  R::NONE,  S::PISTOL, false, false, false, B::NONE},
    {"ri3058_Inventory", "Throwable (flash, ri3058)",      R::NONE,  S::PISTOL, false, false, false, B::NONE},
    {"ri3132_Inventory", "Throwable (flash, ri3132)",      R::NONE,  S::PISTOL, false, false, false, B::NONE},
    {"ri3118_Inventory", "Throwable (grenade, ri3118)",    R::NONE,  S::PISTOL, false, false, false, B::NONE},
    {"ri3131_Inventory", "Throwable (grenade, ri3131)",    R::NONE,  S::PISTOL, false, false, false, B::NONE},
};

const Kind* kind_of(const std::string& raw, std::string& id) {
    const std::string inv = raw + "_Inventory";
    for (const auto& k : KINDS) {
        if (raw == k.id || inv == k.id) { id = k.id; return &k; }
    }
    id = raw;
    return nullptr;
}

Now g_now;
MO* g_go = nullptr;            // the gun's GameObject: what "the same gun" is checked by
MO* g_core = nullptr;          // its app.WeaponGunCore (the custom magazine is asked of it)
float g_looked = -1000.0f;

MO* find_gun_object(MO* player_go) {
    MO* updater = nullptr;
    for (const char* type : {"app.PlayerUpdater", "app.PlayerUpdaterFPS", "app.PlayerUpdaterPl2001", "app.PlayerUpdaterPl2001FPS"})
        if (updater == nullptr) updater = component(player_go, type);
    static bool told_updater = false;
    if (updater == nullptr) {
        if (!told_updater) { told_updater = true; LOGW("%s gun: no player updater found, no gun is seen", TAG); }
        return nullptr;
    }
    MO* weapon = dyn_ptr(dyn_ptr(updater, "get_playerGun"), "get_equipWeaponObject");
    if (weapon == nullptr) return nullptr;
    // 2026-12-25 (F-607): the owner field first. Every weapon core has it (guns, knives, bombs); get_GameObject is asked only
    // without one: a bomb has no such method, and the call was logged as "not found" once a run
    MO* go = field_obj(weapon, "<owner>k__BackingField");
    if (go == nullptr) go = dyn_ptr(weapon, "get_GameObject");
    // 2026-12-25 (RE8-261): a thrown bomb stays "the weapon in hand" for about 10 frames after its object is gone. Asking it for
    // its place and name threw, and two throws rest those calls for EVERYONE for 5 s: a gun drawn right after had no parts
    bool valid = true;
    if (go != nullptr && dyn_value(go, "get_Valid", &valid, sizeof valid) && !valid) { g_core = nullptr; return nullptr; }
    g_core = type_name(weapon) == "app.WeaponGunCore" ? weapon : component(go, "app.WeaponGunCore");
    return go;
}

void clear() {
    if (g_now.transform != nullptr || g_go != nullptr) {
        const unsigned next = g_now.generation + 1;
        g_now = Now{};
        g_now.generation = next;
    }
    g_go = nullptr;
    sides::gun_is_in(false);
}
} // namespace

void refresh() {
    const auto& player = ready::now();
    // 2026-12-30 (RE8-273): the right hand empty and the spare in the left one: the spare is the gun that is worked on, everything here
    // describes it, and sides.h turns the work round. Something in the right hand (the med bottle too): that hand cannot work on it
    const auto& sp = spare::now();
    const bool right = bridge::flag(bridge::S_WEAPON), left = !right && sp.out && !medhand::held();
    if (player.player == nullptr || !(right || left)) { clear(); g_looked = -1000.0f; return; }
    if (left != g_now.spare) g_looked = -1000.0f;
    // 2026-12-31 (RE8-274): its body went over to the other hand: for everything that works on it that is another gun
    if (const bool hung = handed::hung_on_left(g_go); g_now.transform != nullptr && !g_now.spare && !left && hung != g_now.left) {
        g_now.left = hung;
        ++g_now.generation;
        sides::gun_is_in(hung);
    }
    if (now_s() - g_looked < LOOK_S && is_managed(g_go) && is_managed(g_now.transform)) return;
    g_looked = now_s();
    MO* go = left ? sp.object : find_gun_object(player.player);
    if (left) g_core = sp.core;
    if (go == nullptr) { clear(); return; }
    bool custom = false;
    if (is_managed(g_core) && dyn_value(g_core, "get_customizeMagazine", &custom, sizeof custom) && custom != g_now.custom_mag && go == g_go)
        LOGI("%s gun: the %s magazine is fitted now", TAG, custom ? "custom (high-capacity)" : "normal");
    if (go == g_go && is_managed(g_now.transform)) { g_now.custom_mag = custom; return; }
    clear();
    // 2026-12-02 (robot run 1): the FIRST gun of a run changed no generation (clear() counts only when a gun was there),
    // so reload.cpp never saw "a new gun" and kept an empty gun name (its log lines, its kept hold's key)
    ++g_now.generation;
    g_go = go;
    g_now.object = go;
    g_now.spare = left;
    g_now.left = left || handed::hung_on_left(go);
    sides::gun_is_in(g_now.left);
    g_now.core = is_managed(g_core) ? g_core : nullptr;
    g_now.transform = dyn_ptr(go, "get_Transform");
    const std::string raw = read_string(dyn_ptr(go, "get_Name"));
    g_now.kind = kind_of(raw, g_now.id);
    g_now.slide = jointwriter::joint_by_name(g_now.transform, L"Slide");
    // 2026-12-14 (RE8-140): the WCX's charging handle is "Handle", the Dragoon's "Lever" (gun survey 2026-10-24): the
    // slide zone's anchor on a gun that racks and has no "Slide"
    if (g_now.slide == nullptr && g_now.kind != nullptr && g_now.kind->rack)
        for (const wchar_t* n : {L"Handle", L"Lever"})
            if (g_now.slide == nullptr) g_now.slide = jointwriter::joint_by_name(g_now.transform, n);
    // a pump gun's pump (the W870's is "Slide", the M1897's "Reload_Slider"): its front grip zone's anchor until it has a kept hold
    if (g_now.slide == nullptr && g_now.kind != nullptr && g_now.kind->pump) g_now.slide = jointwriter::joint_by_name(g_now.transform, L"Reload_Slider");
    // 2026-12-25 (RE8-224): a gun that opens to load: its drum, or its barrel (breech.h)
    if (g_now.kind != nullptr && g_now.kind->breech != Breech::NONE) g_now.slide = jointwriter::joint_by_name(g_now.transform, g_now.kind->breech == Breech::BREAK ? L"Carrier" : L"Cylinder");
    g_now.magazine = jointwriter::joint_by_name(g_now.transform, L"Magazine");
    g_now.magazine2 = jointwriter::joint_by_name(g_now.transform, L"Magazine_second");
    g_now.custom_mag = custom;
    static std::set<std::string> told;   // one line per gun per launch
    if (told.insert(g_now.id + (left ? " left" : "")).second)
        LOGI("%s gun: %s (%s)%s%s; joints: Slide %s, Magazine %s, Magazine_second %s; magazine %s", TAG,
             g_now.kind != nullptr ? g_now.kind->name : "NOT IN THE TABLE", g_now.id.empty() ? "(no name)" : g_now.id.c_str(),
             g_now.transform != nullptr ? "" : " NO TRANSFORM", left ? ", the spare in the LEFT hand" : "", g_now.slide ? "found" : "none",
             g_now.magazine ? "found" : "none", g_now.magazine2 ? "found" : "none", custom ? "custom (high-capacity)" : "normal");
}

const Now& now() { return g_now; }

bool game_reloads() {
    const auto& player = ready::now();
    if (player.player == nullptr) return false;
    static MO* updater = nullptr;
    static unsigned generation = ~0u;
    if (generation != player.generation || !is_managed(updater)) {
        generation = player.generation;
        updater = nullptr;
        for (const char* type : {"app.PlayerUpdater", "app.PlayerUpdaterFPS", "app.PlayerUpdaterPl2001", "app.PlayerUpdaterPl2001FPS"})
            if (updater == nullptr) updater = component(player.player, type);
    }
    bool on = false;
    return updater != nullptr && dyn_value(dyn_ptr(updater, "get_playerstatus"), "get_isReload", &on, sizeof on) && on;
}

bool is(const char* kind_id) { return g_now.kind != nullptr && std::strcmp(g_now.kind->id, kind_id) == 0; }

} // namespace vr8::gun
