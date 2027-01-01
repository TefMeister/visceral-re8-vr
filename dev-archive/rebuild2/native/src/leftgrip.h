// leftgrip.h -- rebuild 2 (2026-12-01, RE8-105 step 2; design items 27 + 30, b178's zones / whichpart / rack holds /
// re8_vrz_begone_grip.lua): THE LEFT HAND ON THE GUN, mechanics first (Tefa 2026-12-01: "hand goes where is expected,
// even roughly - it can always be tuned in later").
//
// Every place the left hand can take hold is a ZONE riding the gun: a sphere around an anchor (the gun's Slide or
// Magazine joint, or the gun hand's own grip spot), moved by an offset in the gun's own axes. Tefa's tuned sizes and
// places from b178 (zones.json) are in data/gripdata.txt, one gun at a time. Pressing LG with the left hand inside one or
// more zones takes the NEAREST (measured in that zone's own radii, b178's whichpart); the hand then holds that part, in
// the gun hand's frame, until LG is let go: the kept HOLD for that gun + part (b178's grip_spots.json and hand_holds.json,
// in gripdata.txt), or, for a part with none yet, the hand as it came, kept from then on (gripdata-learned.txt).
//
// The hand is put there by setting the left hand IK's target and solving it again, through the joint writer
// (jointwriter::ask_hand_target), at PrepareRendering post, after praydog's last hand solve. praydog's own dock is kept off
// meanwhile (nodock.h). No racking, no magazine moving yet: steps 4 and 5.
#pragma once
#include "base.h"

#include <memory>
#include <string>
#include <vector>

namespace vr8::zoneshape { struct Row; }   // zoneshape.h: a row's nodes and its grip animation zone (RE8-370, RE8-369)

namespace vr8::leftgrip {

enum class Part : int { NONE = 0, GRIP = 1, SLIDE = 2, SLIDE_LEFT = 3, MAG = 4, MAG_HC = 5 };   // MAG_HC: the high-capacity magazine: its own zone (zones.json "mag-hc" over "mag") and hold
const char* part_name(Part p);

void pose();              // PrepareRendering post, before jointwriter::flush()
Part docked();            // the part the left hand holds now (NONE = free)
// where the dock asked the left hand's IK target to be at this frame's pose() (false = not docked): what is drawn
// while docked is THIS, not the controller (reload.h: a spare in a docked hand rides the docked hand)
bool dock_target(Vec3& p, Quat& q);
// 2026-12-27 (RE8-346, steer.h): the same target in the right hand target's frame (the gun hand's, as pose() read it)
bool dock_socket(Vec3& s);
// 2026-12-02 (reload.h):
Part hand_in();           // the zone the real left hand is in right now, held or not (NONE = none)
void take_now();          // dock on that zone at the next pose() as if LG had just been pressed (LG must be held)
// 2026-12-25 (RE8-224, gateload.h): dock on that part at the next pose() wherever the hand is (LG must be held; a part held now is
// let go for it): on its kept hold, or, with none yet, turned as the hand is and at `at` (the gun hand's frame; nullptr = as it came)
void dock_on(Part part, const Vec3* at);
// 2026-12-29 (RE8-353, griprules.h): dock on the magazine that has just gone in, from where the hand carried it (LG must be held)
void dock_on_mag();
bool masked();            // the hand holds the magazine but is drawn in the two-handed grip
bool mag_hold_counts();   // the hand sits on the magazine by the magazine's OWN hold: what reload.h measures its carrying hold from
void release(const char* why);   // let go now; a fresh LG press takes hold again
void find_hand_iks();     // looks the two hand IKs up now (wall.h needs them with no gun in the hand)
// 2026-12-30 (sides.h): THE WORK HAND: the one that works on the gun in hand: the left one, and the right one on a gun in the left hand
bool real_work_hand(Vec3& world);                    // its controller in the game world (the app's hand while puppet is on)
bool controller_work(Vec3& world);                   // ... never the puppet
MO* ik_gun();    // ... of the hand that HOLDS the gun
MO* ik_work();                                       // its hand IK, and that IK's target as it stands right now
bool ik_target_work(Vec3& p, Quat& q);
bool app_has_hand();                                 // the app (puppet.h) holds the work hand: it only ever holds the left one
bool room_to_world(const Vec3& room, Vec3& world);   // a point of the bridge's room space in the game world
// 2026-12-14 (RE8-136): the sphere of a zone the left hand (the controller, or the app's hand) is inside is drawn
// see-through, so the hand and the part show; off with zones.json "_visual" "see_through": false
bool hand_inside(const Vec3& centre, float radius_m);
bool hand_inside_line(const Vec3& a, const Vec3& b, float radius_m);   // 2026-12-18 (RE8-180): a stretched zone
bool spheres_on();        // ALL the tuning spheres are wanted: zones.json "_visual" "show": true, or a file spheres.txt in the data folder
// one sphere is wanted: all are, or its row is the one open in the Grip Zones window (zones_open.json "key"; Tefa
// 2026-10-30: "only the dropped down menu shows the spheres"). The window's row names: "part" (the slide), "slide-left",
// "mag", "mag-hc", "grip", "well".
bool sphere_wanted(const char* window_key);
// a zone's numbers from zones.json for the gun in hand (its own over "default"): false when the file names none
bool zone_numbers(const char* key, Vec3& offset, float& radius_m);
// 2026-12-05 (puppet.h): the hand's source. real_work_hand() and the grip below hand back the app's puppet hand while
// puppet mode is on, the controller otherwise; controller_left() is always the controller itself.
bool controller_left(Vec3& world);                   // the left controller in the game world, never the puppet
bool ik_target_left(Vec3& p, Quat& q);               // the left hand IK's target as it stands right now
bool grip_held();                                    // the work hand's grip: the controller's, or the app's while puppet is on
// 2026-12-22 (boltright.h): a controller itself (never the puppet) in the game world, its place and its turn
bool controller_world(bool right, Vec3& p, Quat& q);
bool controller_room(bool right, Vec3& p, Quat& q);    // ... and in the bridge's room space, as the loader reports it
MO* ik_left();            // the player's left / right hand IK (app.PlayerHandTouch HandIK [1] / [0]); nullptr = none
MO* ik_right();
// 2026-12-06 (RE8-107 step 2c, Enhanced VR Presence's Grip zones tab): every zone of the gun in hand as measured at the last
// pose(), by the Grip Zones window's row name ("part" = the slide, "slide-left", "mag", "mag-hc", "grip", "well"):
// its middle in the world and its size. The app puts the held hand on one and lists them for picking in the picture.
// 2027-01-01 (RE8-370 / RE8-369, zonenear.h): and how it stands on the gun: the joint it hangs from (anchor), the gun's turn, its
// offset as zones.json has it, whether that joint is a moving part's, its stretch, and its shapes (null = a plain sphere or stretched zone)
struct ZoneNow { std::string key; Vec3 centre{0, 0, 0}; float r = 0.0f; bool fitted = true;
                 Vec3 anchor{0, 0, 0}; Quat gq{0, 0, 0, 1}; Vec3 off{0, 0, 0}; bool onpart = false; float len = 0.0f; std::shared_ptr<const zoneshape::Row> shape; };
const std::vector<ZoneNow>& zones_now();
bool zone_place(const std::string& window_key, Vec3& centre, float& r);
// 2026-12-26 (F-691, wall.cpp): how far the left palm (zone_hand: what the zones are measured from), moved back by `back`,
// is from the edge of the nearest zone it could take on the gun in hand, metres (negative = inside); false = no such zone
bool zone_gap(const Vec3& back, float& gap_m);
bool has_hold(const std::string& window_key);   // a kept hold for this gun + that part (the dock would draw the hand there)

} // namespace vr8::leftgrip
