// gun.h -- rebuild 2 (2026-12-01, RE8-105 step 1; design item 4): the gun in Ethan's hand, found once per look and
// read by every gun part. Read only: nothing here moves, makes or asks for anything.
//
// The chain is b178's player.cpp: the player's updater (the "FPS" one in Village; the plain and Chris's names are
// asked too) -> get_playerGun -> get_equipWeaponObject -> the gun core's owner GameObject -> its Transform. Its
// name is the weapon id ("ri3046" or "ri3046_Inventory"), turned into the table's form by the KINDS table below
// (b178's weapons.cpp, the data only). Looked up again every LOOK_S while a weapon is out, so a swap is seen;
// `generation` goes up whenever the gun object changes, and a part that keeps joints drops them then (rule 7).
#pragma once
#include "base.h"

#include <string>

namespace vr8::gun {

enum class Reload { NONE, MAG, ROUND };   // NONE: melee or not handled (the game's own reload stays)
enum class Shape { PISTOL, LONG };
enum class Breech { NONE, CYLINDER, BREAK };

struct Kind {
    const char* id;          // "ri3046_Inventory"
    const char* name;        // "LEMI"
    Reload reload;
    Shape shape;
    bool rack;               // an empty gun needs a slide / bolt / charging-handle rack after a magazine
    bool pump;
    bool bolt;
    Breech breech;
};

struct Now {
    MO* transform = nullptr;      // the gun's via.Transform; nullptr = no gun in hand
    MO* object = nullptr;         // its via.GameObject (2026-12-02: the pool's second magazine is a copy of its mesh)
    MO* core = nullptr;           // its app.WeaponGunCore (the rounds, the magazine's mesh parts); nullptr = not found
    std::string id;               // the table's form when known, else the raw name
    const Kind* kind = nullptr;   // nullptr = a gun the table does not know (it is logged once)
    MO* slide = nullptr;          // the gun's joints by Village's names (headset log 2026-10-18; gun survey 2026-10-24);
    MO* magazine = nullptr;       // nullptr when the gun has none
    MO* magazine2 = nullptr;      // "Magazine_second": b178's reload carried it along with "Magazine"; what it is on
                                  // each gun is not written down (the LEMI's high-capacity magazine? not checked)
    bool custom_mag = false;      // the gun's custom (high-capacity) magazine is fitted: app.WeaponGunCore.get_customizeMagazine
                                  // (b178 magdisp.cpp); read at every look, so a change at the shop is seen
    unsigned generation = 0;      // +1 whenever the gun object changes (or goes away)
    bool left = false;            // it is in the LEFT hand: the spare (2026-12-30, RE8-273), or any gun in the left-handed profile (2026-12-31, RE8-274).
                                  // sides.h says the same to the parts that work on a gun
    bool spare = false;           // it is the spare (spare.h): the game's right-hand place is empty
};

// 2026-12-22 (RE8-207): the joint a shotgun's shell rides, by gun (gun survey 2026-10-24: the M1897 has "Bullet", the
// W870 "ShotgunCartridge_FK_0"; the old build's reload.cpp asked both, rebuild 2 had carried over only the first)
inline const wchar_t* const SHELL_JOINTS[] = {L"Bullet", L"ShotgunCartridge_FK_0"};
void refresh();          // UpdateBehavior pre, after ready::refresh()
const Now& now();
inline bool in_right() { return now().transform != nullptr && !now().spare; }   // something is in the game's RIGHT-HAND PLACE (a gun, the knife, a bomb), whichever hand its body hangs on
bool is(const char* kind_id);   // the gun in hand is this one ("ri3046_Inventory")
// F-592: the game's OWN reload is playing: the loader's own test (RE8VR.cpp: the player updater's status, get_isReload). While it
// is, the loader puts the left hand on the reload motion instead of on its controller
bool game_reloads();

} // namespace vr8::gun
