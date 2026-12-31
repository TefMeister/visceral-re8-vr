// spare.h -- rebuild 2 (2026-12-30, RE8-273): THE SPARE HANDGUN: a second pistol in the LEFT hand, from the left back spot.
//
// Tefa (2026-12-30): "LG takes it out, only Lemi or 1911 handgun"; "spare goes back with LG press again"; which of the two it is, the mod
// picks (sparerule.h, with Tefa's words). The holster it lives in is the left back spot (backspots.h); the journal went to the map menu.
//
// HOW IT IS IN THE HAND. The game has a second place for a weapon beside the one in the right hand: app.EquipController.equipWeaponOther
// (the weapon itself, the name of a mounting, a slot). A carried gun has its body from the start, drawn or not [verified-live 2026-12-30,
// n=1: the M1897, never drawn], so the weapon is taken straight out of the case. The mounting named is the Wolfsbane's left one, the game's
// own for a revolver in the left hand: it hangs the gun on the left hand's weapon joint. No plain pistol has a left mounting, so the gun is
// then set to ITS OWN right mounting, read from the game and mirrored (sidestable.h).
// Both calls are made by the request gate only (RULE 5).
//
// THE GAME'S OWN ENTRY. EquipController.EquipOtherWeaponSlot[1] lists the weapon in that place. When the right hand takes the spare over, the game
// leaves it listed and from then on refuses to put it there again (equipWeaponOther returns without a word) [verified-live 2026-12-30, simulator,
// n=6 refusals; cleared by hand it came out again, n=1]. So a stale entry is cleared, at the loss and once more before each take-out.
// THE LEFT HAND'S WEAPON JOINT (L_Wep) sits on the hand with a pistol in the right hand; the shotgun's body motion carries it half a metre away
// [measured 2026-12-30: -10, -1, -49 cm]: pose() puts it back at its base while the
// spare is out [verified-live 2026-12-30, simulator: UpdateMotion post 57.5 cm from the hand, PrepareRendering post to the drawing 9.2 cm, as with the LEMI].
//
// It is taken for gone when the game takes it (the same gun in the right hand, a load, sold): the next press takes it out again.
// spare.txt in the data folder: the item number of the last spare. Switch "spare" in off.txt.
// [compile-verified 2026-12-30; the calls tried by hand through the probe; this file never run]
#pragma once
#include "base.h"

#include <cstdint>
#include <string>

namespace vr8::spare {

struct Now {
    bool out = false;            // in the left hand now
    uint32_t item = 0;           // the gun of the spare holster, out or in it; 0 = the holster is empty
    MO* core = nullptr;          // its app.WeaponGunCore, its object and its transform; only while it is out
    MO* object = nullptr;
    MO* transform = nullptr;
    unsigned generation = 0;     // +1 each time it comes out or goes
};

const Now& now();
// it is in the left hand BESIDE something in the right one (a gun, the knife, the med bottle): the left hand has no other job then: its grip
// and trigger mean nothing to the right hand's gun, it takes no magazine and docks on nothing. false while the right hand is empty: the
// spare is then the gun that is worked on (gun.cpp, sides.h)
bool beside();
void frame();                    // UpdateBehavior pre, after ready::refresh() and before gun::refresh(): is it still there, which gun is it
// 2026-12-31 (RE8-274, handed.cpp), inside a request of the gate: a gun's own mounting in the right hand, or the same mirrored for the left one;
// false = the game has none. And the item number of what the game has in its right-hand place, 0 = nothing
bool mounting(uint32_t item, bool mirrored, Vec3& p, Quat& q);
uint32_t item_in_right_place();
void pose();                     // PrepareRendering post, before every part that reads a gun: the left hand's weapon joint put back on the hand
void press(const char* who);     // the grip in its spot: out, or back
std::string state_json();        // ,"spare":{...}

} // namespace vr8::spare
