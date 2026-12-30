// jointwriter.h -- rebuild 2 (design item 2): THE joint writer. RULES 1, 2 and 3 live here.
//
//   Rule 1: joints are written at PrepareRendering only (post, after praydog's layer). Never at BeginRendering:
//           a joint written there stops the engine drawing other things anew (b177, the lift glitch, measured).
//   Rule 2: no hook on via.Joint's or via.Transform's setters; this file calls them, nothing intercepts them.
//   Rule 3: one writer per joint per frame. A part asks ("this joint, this local rotation"); flush() writes each
//           joint once, parts in the fixed order of `Owner` below (who runs last is decided HERE, in one table,
//           not by load order). A second ask for the same joint in one frame is refused and logged once per pair.
//
// No part calls a joint setter itself. tools/build.sh fails the build when a source file other than this one
// names a via.Joint setter, or when any names BeginRendering.
//
// 2026-12-02 (the reload, the object pool, the hand wall): three more kinds of ask, the same rules. A joint's
// place (world or local, with its turn), a joint's scale (a magazine that is out of the gun is drawn at no size),
// and the place, turn and size of one of OUR OWN objects (a pool object's transform: never a game object's).
#pragma once
#include "base.h"

namespace vr8::jointwriter {

// The order joints are written in: a part lower in this list wins a joint over a part above it ONLY by being the
// one that asked; two asks for one joint in a frame are a fault, and the FIRST in this order is the one written.
// For a hand IK the same: the first in this order places the hand this frame (the others are refused, counted).
enum class Owner : int {
    FingersRest = 0,     // fingers.cpp: an empty hand's fingers held still
    HandPose,            // handpose.cpp: a hand at a spot on the gun, on Hand Poser's pose for it (2026-12-09, RE8-107 2e)
    CarryArms,           // carryarms.cpp: the game's own arms held steady while Rose is carried
    SleepHands,          // sleephands.cpp: an arm held where it was while its controller is asleep
    SpineStill,          // spinestill.cpp: the lower spine's turn toward the view taken out again
    DoorLeaf,            // doors.cpp: an open door's leaf, as far as the hands and the body have pushed it
    PartMove,            // partmove.cpp: a gun's moving part (slide, pump, bolt) as far as it is pulled (2026-12-14, RE8-140)
    BoltRight,           // boltright.cpp: the right hand on a bolt while the left hand carries the rifle (2026-12-22, RE8-223)
    Breech,              // breech.cpp, gateload.cpp, gunrounds.cpp: a drum, a barrel, a cover, the rounds, the hand on them (2026-12-25, RE8-224)
    Reload,              // reload.cpp: the magazine's joints; the left hand while it seats a magazine (2026-12-02)
    LeftGrip,            // leftgrip.cpp: the left hand IK's target on a part of the gun (2026-12-01, RE8-105)
    Puppet,              // puppet.cpp: the left hand on a move's pose while the app says so (2026-12-05, RE8-107)
    Wall,                // wall.cpp: a hand held out of the other hand and the other forearm (2026-12-02, RE8-104)
    Pool,                // pool.cpp: the pool's own objects (spheres, the second magazine) (2026-12-02)
    HeldItem,            // medhand.cpp: the med bottle's own turn in the right hand (2026-12-29, F-728)
    Kick,                // kick.cpp: the gun hand's target pushed by the recoil kick (2026-12-11, RE8-133); moved at once, see below
    BodyPoser,           // bodyposer.cpp: the body's own sizes: bone lengths, thickness, the hands' size (2026-12-11, RE8-112)
    ArmStretch,          // armstretch.cpp: the arms' joints moved out along their bones past the arm's reach (2026-12-06)
    Count,
};
const char* owner_name(Owner owner);
std::string state_json();   // ,"magwrite":{...}: the magazine's writes last flush: asked, where the joint stood before and after (2026-12-29)

void ask_local_rotation(Owner owner, MO* joint, const Quat& rotation);
bool read_local_rotation(MO* joint, Quat& out);
MO* joint_by_name(MO* transform, const wchar_t* name);

// a joint's place and turn, in the world or in its parent's space; a joint's own scale (asked beside a place by the
// same owner: its own "one per joint")
void ask_joint_world(Owner owner, MO* joint, const Vec3& position, const Quat& rotation);
void ask_joint_local(Owner owner, MO* joint, const Vec3& position, const Quat& rotation);
void ask_joint_scale(Owner owner, MO* joint, const Vec3& scale);
// 2026-12-06 (armstretch.h): a joint's place on its parent's bone ONLY; its turn stays whoever's it is this frame. Its own
// "one per joint" (beside a turn asked by another part: the sleeping arm's held turns and the stretch can both stand).
void ask_local_position(Owner owner, MO* joint, const Vec3& position);
// one of our OWN objects (pool.h): its transform's place, turn and size in the world
void ask_transform(Owner owner, MO* transform, const Vec3& position, const Quat& rotation, const Vec3& scale);
// 2026-12-29 (medhand.h, F-728): THE ONE GAME OBJECT TURNED HERE: the med bottle the game itself has hung on the hand's joint: its turn on
// that joint, as praydog's loader writes it for his own gesture. Its place stays the game's.
void ask_item_turn(Owner owner, MO* transform, const Quat& local_rotation);
// 2026-12-20 (F-488): one of our OWN objects placed NOW, after flush() (pool::pose_late()): a shape asked from the gun
// and hands as drawn lands on the same frame. Never a game joint or transform: the pool's objects only.
bool place_own_object_now(MO* transform, const Vec3& position, const Quat& rotation, const Vec3& scale);

// 2026-12-01 (RE8-105 step 2): a hand IK's TARGET moved and the IK solved again, after praydog's last solve (his
// update_hand_ik, PrepareRendering pre). One ask per IK per frame (rule 3 for the arm); applied in flush() BEFORE the
// joint asks, so a part that turns a finger joint still has the last word on it.
void ask_hand_target(Owner owner, MO* ik, const Vec3& position, const Quat& rotation);
// the hand target that flush() will use for this IK this frame (the first asker in Owner order); false = none asked
bool asked_hand_target(MO* ik, Vec3& position);

// 2026-12-11 (bodyposer.h, RE8-112): A BONE'S LENGTH. A joint's place on its parent's bone written BEFORE the arm is solved
// again, so the game's own two-bone solve works with the new length and the hand still lands on its target
// [measured 2026-12-11, simulator: lengths x1.3, x1.5 / x0.8, x0.5 / x1.5 written then app.AnimIK2Bone.calc: the hand
// 0.00002 m from its target; written with no new solve: 0.13 m off]. `ik` = the arm's hand IK to solve again after the
// write (nullptr: a joint the solve does not read, a twist joint). One ask per joint per frame, the first in Owner order.
void ask_bone_place(Owner owner, MO* joint, const Vec3& local_position, MO* ik);

// 2026-12-11 (kick.h, RE8-133): a hand IK's target moved NOW, not at the flush, so the parts that run after it this frame
// read the moved target (the left hand's dock measures from the gun hand); the arm is solved again at the flush. Only
// for a part that runs BEFORE every part that reads that target (plugin.cpp's order). false = could not be written.
bool move_hand_target_now(MO* ik, const Vec3& position, const Quat& rotation);
// a joint's place and turn on its parent, written at once: for what every later part of this frame reads (2026-12-30, spare::pose: the left hand's weapon joint)
bool joint_local_now(MO* joint, const Vec3& position, const Quat& rotation);

// 2026-12-16 (fingerwall.h, RE8-164 stage 3): AN EXTRA TURN on top of a joint's local rotation, whoever has the joint
// this frame: rule 3 stays whole (still one WRITE per joint), the extra is multiplied in at that one write
// (asked rotation x extra). A joint nobody asked for is written as "what it holds now x extra"; what was written is
// remembered so a frame drawn twice does not add the extra twice, and the frame the extra stops the joint is put
// back once. One extra per joint per frame (a second is ignored).
void ask_extra_turn(MO* joint, const Quat& extra);
// 2026-12-22 (RE8-220, quickcross.cpp; that file is in archive/ since 2026-12-26, nothing asks this now): a SCREEN element (a GUI panel or text, never a joint) put at x, y of the game's
// GUI, now. It lives here only so every position setter stays in this one file (rules 2-3's scan). false = the call failed.
bool place_gui_now(MO* gui_element, float x, float y);
// 2026-12-22 (boltright.h, RE8-223): THE GUN IN HAND CARRIED BY THE OTHER HAND. The one game object's transform this file
// writes: the gun's own, its place and turn in the world, NOW (the parts that run after it this frame read the gun where it
// is carried) and once more at the end of flush() (the arm solves in flush() move the hand it hangs on). One gun per
// frame; only boltright.cpp asks. false = could not be written.
bool carry_gun_now(MO* gun_transform, const Vec3& position, const Quat& rotation);
// ... and its own place and turn on its parent put back when the carrying ends (what was read before the first carry)
bool put_gun_back_now(MO* gun_transform, const Vec3& local_position, const Quat& local_rotation);
// 2026-12-30 (spare.h, RE8-273): THE SPARE GUN set to its mounting on the left hand, once, right after the game hung it there
bool mount_item_now(MO* transform, const Vec3& local_position, const Quat& local_rotation);
void flush();     // post-PrepareRendering, once per frame; plugin.cpp calls it after every part has asked

} // namespace vr8::jointwriter
