// holsters.h -- rebuild 2 (2026-12-17, RE8-160; Tefa 2026-12-14: "yes please if can be done with Opus"): THE FOUR WEAPON
// HOLSTER SPOTS BACK, as b178 had them (dev-archive/native/lua/visceral_re8_holsters.lua, Tefa's idea 15 of 2026-10-24:
// "holsters like re2 ... 4 diagonal points - LEFT SHOULDER, RIGHT SHOULDER, LEFT HIP, RIGHT HIP"; the one control layout of
// every Visceral mod). Each spot belongs to one of the game's quick slots (b178, Tefa's RE2 layout of 2026-10-05): right
// shoulder = Up, right hip = Right, left hip = Down, left shoulder = Left.
//
// STEP A (this file): the spots exist, are tuned and are seen. Each is a place from the head, turned with the head's left /
// right only and held at Ethan's head while the app's fly switch is on (the ammo pouch's rule, RE8-155: body_spot() below is
// that rule, and reload.cpp's pouch now uses it too). Numbers in holsters.txt (cm), one line in TABLE's order; handed to
// the MCP Game Bridge as holster.<key>_right / _up / _fwd / _size (metres), so Enhanced VR Presence's Holsters tab lists
// the four beside the pouch with no change of its own. The open row's sphere is drawn (zones_open.json key = <key>). The
// RIGHT controller in a spot is tracked (in / out, the log and evp_state "holsters"), the ground for step B.
// STEP B (2026-12-17): the RIGHT GRIP PRESSED (its edge, the bridge's S_R_GRIP as leftgrip.cpp reads S_L_GRIP) while the
// right controller is in a spot asks the request gate to draw that spot's quick-slot gun: the active inventory's
// getItemFromQuickSlot(slot, false) (b178's call; the slot number from app.InventoryManager.QuickEquipSlotNo, else
// app.QuickSlotName, by its name), then gunpick.cpp's equip route (proven b252: set_RequestedItem + equipWeapon). An
// empty slot, a slot holding no gun (the knife, medicine) or the gun already in hand: one log line, nothing done.
// STEP C (2026-12-22, RE8-220, b290): RG in the spot of the weapon in hand puts it back: the weapon change's
// removeWeaponWithNoAction() alone (removeWeapon(true/false) leave it in the hand) [measured live, pretend headset: LEMI,
// M1897 and the knife away and out again, 7 presses in a row]. Any weapon of a slot comes out, the knife too.
// A BOMB BY GRIP (2026-12-25, RE8-260): RG is also the game's AIM (re8_vr.lua: LT), and in Village a throwable is wound up by
// aim and thrown when aim is let go: a pipe bomb drawn or put away by RG went off at Ethan's feet [measured, simulator, 4 of 4].
// 2026-12-25 (RE8-262, Tefa: "RG takes it out, RT held and released mid throw throws it"): with a throwable in hand RG is never aim
// nor throw any more (re8_vr.lua, lua/visceral_re8_throw.lua); what follows still holds for the press that draws one or puts it away.
// So RG is not handed over as aim (aim_back() -> the bridge's S_BLOCK_AIM) while the open hand is in a spot, and through a press
// made there when a throwable is drawn or in hand, until RG is let go. A throwable's own spot takes it back like a gun's.
// The quick-slot cross as the four holster points (quickcross.cpp) came out 2026-12-26 (RE8-220): the weapon cards took its place (tablets.h); crosshide.cpp keeps the game's own cross hidden.
// TWO THINGS A SPOT (2026-12-25, RE8-270, Tefa: "is there a way to add knife, land mine, pipe bomb, as alternitive to the 3 main
// hlosters, all except left hip - drawn with the long hold of RG?"): a short press, or the hand pulled out of the spot, is the quick slot's
// weapon as ever; RG held HOLD_S in the spot is the spot's SECOND thing (holstermath.h, the rule; native/tests/holstertest.cpp). Which thing
// that is: second_items.txt, one line a spot, "<spot> <thing>" with thingslist.h's words, read again as holsters.txt is. The second thing
// comes out of the case by its number: it needs no quick slot. The left hip has one meaning always. A spot whose quick slot holds that very
// thing (the knife at the left shoulder, as the game sets it) has one meaning too. This file does not change what a quick slot holds.
// The right hand's two spots on the back (backspots.h) are chosen here with the four, so one press is never two spots'.
// Switch "seconditems" in off.txt: every press is the main weapon's, at once, as before.
// Switch "holsters" in off.txt. [verified-live 2026-12-25, simulator, robot; note 2026-12-24c]
#pragma once
#include "base.h"
#include "thingslist.h"

#include <cstdint>
#include <string>

namespace vr8::holsters {

constexpr int SPOTS = 4;
constexpr const wchar_t* FILE_NAME = L"holsters.txt";
constexpr const wchar_t* SECOND_FILE = L"second_items.txt";
constexpr int LEFT_HIP = 2;                   // the one spot with no second thing
constexpr float FILE_EVERY_S = 0.5f;          // re-read twice a second (the Holsters tab tunes it live)
constexpr float LEAVE_K = 1.4f;               // a hand inside stays inside until this many sizes away (b178: 20 cm in, 28 out)
// the ends the file's numbers are kept inside (cm): the Holsters tab's slider ends
constexpr float RIGHT_LO = -60.0f, RIGHT_HI = 60.0f, UP_LO = -120.0f, UP_HI = 0.0f, FWD_LO = -60.0f, FWD_HI = 60.0f, SIZE_LO = 5.0f, SIZE_HI = 40.0f;

struct Spot {
    const char* key;       // the bridge's and zones_open.json's name: holster.<key>_right ...
    const char* slot;      // the game's quick slot it belongs to (step B)
    float right_cm, up_cm, fwd_cm, size_cm;   // b178's numbers (Visceral RE2's), the size its ENTER_M
};
// THE TABLE: b178's SPOTS (side, up, forward from the headset, metres) and ENTER_M 0.20, in cm
constexpr Spot TABLE[SPOTS] = {
    {"right_shoulder", "Up",    28.0f, -22.0f, -8.0f, 20.0f},
    {"right_hip",      "Right", 20.0f, -62.0f,  2.0f, 20.0f},
    {"left_hip",       "Down", -20.0f, -62.0f,  2.0f, 20.0f},
    {"left_shoulder",  "Left", -28.0f, -22.0f, -8.0f, 20.0f},
};

void frame();     // UpdateBehavior pre: holsters.txt, the right controller in / out of each spot
void pose();      // PrepareRendering post, before pool::pose(): the open row's sphere
// THE RULE every body spot follows (the pouch's, RE8-155): metres right / up / forward of the head, turned with the head's
// left / right only, the head held where it was while the fly switch is on. Room space, as the bridge hands it over.
bool body_spot(float right_m, float up_m, float fwd_m, Vec3& room);
// n spots' right / up / forward / size (cm) out of a file of plain numbers, the table's own where the file has none; true = something changed
bool read_places(const wchar_t* file, const Spot* table, int n, float (*cm)[4]);
// 2026-12-25 (RE8-246 T4, the weapon tablets): the weapon in spot s's quick slot by its number, 0 = none (a read, asks for nothing) ...
uint32_t slot_weapon(int s);
// ... and that weapon taken in hand, or put away when it is the one in hand: asked of the request gate, as RG in the spot does
void take(int s);
void take_thing(things::Thing t);   // 2026-12-25 (RE8-270): the same for a thing of thingslist.h, by its number; the med drink is drunk (heal.h)
bool aim_back();  // the right grip belongs to a holster now, not to the game's aim (plugin.cpp writes S_BLOCK_AIM)
std::string state_json();   // for evp_state.json: ,"holsters":{"in":"<key>"|"",...}

} // namespace vr8::holsters
