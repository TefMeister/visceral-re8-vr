// pool.h -- rebuild 2 (2026-12-02, design item 6): THE OBJECT POOL. RULE 4 lives here.
//
// Nothing is made or deleted while a part is at work. Everything the mod shows that the game does not have (the
// zone spheres, the hand wall's outline spheres, the second magazine) is made HERE and only here:
//   - on the main thread, at ONE fixed point of the frame (UpdateBehavior pre, plugin.cpp, after the request gate);
//   - only while the player is there, the hands are the player's (no load, no cutscene) and the player has been the
//     same object for STEADY_S;
//   - at most one making step per frame, and only for a thing a part has asked for at least once (a run with every
//     test mode off makes no sphere at all);
//   - once: an object is then only shown, hidden and moved. The pool NEVER destroys one. The game does, when its
//     scene goes; the pool then lets go of its holds (one add_ref, one release each, rule 7) and forgets them, and
//     makes them again in the new scene when a part asks.
// A part asks every frame for what it wants shown ("this sphere here, this big"); what nobody asked for this frame
// is hidden. The places are written through the joint writer (the only code that names a transform setter), at
// PrepareRendering post, after the hands are final: a sphere on a hand sits on the hand as drawn.
//
// What it rests on (b178's Lua, read 2026-12-02; the knowledge, no code copied in whole):
//   - visceral_re8_zones.lua: the sphere is Village's test ball (sm00_111_testball) with the squares material
//     (vfx_default_axis); resources go to the game's setters inside HOLDERS, never bare; the model loads in the
//     background, so setMesh is tried again until getMesh answers; the material is set ONCE per object (a second
//     set_Material crashed the game, 2026-10-30); the size is the ball's known half size, never measured from the
//     mesh (get_ModelLocalAABB on a fresh sphere crashed, 2026-10-30).
//   - visceral_re8_mag2.lua: the second magazine is a copy of the gun's own mesh with only its magazine part shown,
//     its Body joint 100 m under the floor and its Magazine joint written where the magazine is; the gun's own
//     plain drawing settings are copied onto it once (without them the hand showed through it, 2026-11-14).
// [verified-live 2026-12-25, simulator, robot; note 2026-12-24c; every step logs once]
#pragma once
#include "base.h"

namespace vr8::pool {

// the spheres, by who uses them (fixed slots: a part never takes another part's)
enum Ball : int {
    ZONE_FIRST = 0, ZONE_COUNT = 6,      // leftgrip.cpp: the grip zones riding the gun
    POUCH = 6,                           // reload.cpp: the ammo pouch spot at the left hip
    WELL = 7,                            // reload.cpp: where a magazine goes in
    WALL_FIRST = 8, WALL_COUNT = 16,     // wall.cpp: the hand wall's shapes as rows of spheres
    // 2026-12-14 (RE8-136, Tefa: the zone spheres "see-through while the left hand is inside one"): a SEE-THROUGH TWIN for
    // each of the first eight (the six zones, the pouch, the well): the same ball with NO material (the game's squares
    // look, which the hand and the gun show through). The solid ball's material has no opacity of any kind [measured
    // 2026-12-14, simulator: BaseColor's alpha, ForceAlphaTest, AlphaTestRef and Translucency each tried live, the ball
    // stayed solid], and a material is set once per object, so see-through is another object, not a setting.
    THRU_FIRST = 24, THRU_COUNT = 8,
    HOLSTER_FIRST = 32, HOLSTER_COUNT = 4,   // 2026-12-17 (RE8-160): holsters.cpp: the four weapon holster spots, in TABLE's order
    // 2026-12-17 (RE8-164 stage 2): fingerwall.cpp's finger shapes, SHOW THE SHAPES: per arm 5 fingers x (3 joints + the
    // tip) + the palm + the forearm = 22, both arms 44. Made only once SHOW is on (a part asks first), one a step.
    FINGER_FIRST = 36, FINGER_COUNT = 44,
    BALLS = 80,                          // the fixed slots above
    // 2026-12-18 (RE8-179, Tefa: "can i spawn more of these balls, as many as i need"): THE ADDED ZONE SPHERES on the
    // hands (fingerwall.cpp, handzones.json), EXTRA_PER_ARM an arm. The slots past BALLS are not kept in a fixed
    // list: the pool's list grows the first time a slot is asked for, and a slot never asked for costs nothing.
    EXTRA_FIRST = 80, EXTRA_PER_ARM = 128,
    // 2026-12-19 (RE8-198): the gun in hand's own collision shapes (gunshapes.cpp, gunshapes.json), drawn WITH depth
    GUN_FIRST = EXTRA_FIRST + 2 * EXTRA_PER_ARM, GUN_COUNT = 64,
    // 2026-12-22 (RE8-219 F / RE8-238): solids.cpp: the shapes on the body and in the world, drawn WITH depth
    SOLID_FIRST = GUN_FIRST + GUN_COUNT, SOLID_COUNT = 96,
    // 2026-12-25 (RE8-270): backspots.cpp: the two spots on the back, in its TABLE's order
    BACKSPOT_FIRST = SOLID_FIRST + SOLID_COUNT, BACKSPOT_COUNT = 2,
    BALLS_MAX = BACKSPOT_FIRST + BACKSPOT_COUNT,
};

void frame();                 // UpdateBehavior pre: the making steps, the show / hide switches
void pose();                  // PrepareRendering post, before jointwriter::flush(): the places
// 2026-12-20 (F-488): after the flush and every part that asks from the drawn gun and hands (gunshapes::place(),
// fingerwall::after_flush()): the balls asked since pose() placed NOW, on this frame. Returns how many.
int pose_late();
MO* object_transform(int index);   // a READY ball's own transform (nullptr: none), for read-back checks

// THE SPHERES' COLOURS BY PART GROUP (RE8-122, Tefa 2026-12-11: "slides, bolts and pump handles are always same
// colour, drum the same colour ... mag, front grip, parts to be grouped by different colour spheres"). The colour of
// each group is one row of COLOURS in pool.cpp; every gun uses the same table.
enum class Colour : int { MOVING = 0, MAG, FRONT_GRIP, DRUM, WELL, HOLSTER, WALL, FINGER, COUNT };
// moving = the slide, the bolt, the pump handle (any side); holster = the pouch and every holster spot

// asked every frame the sphere should show: its middle in the world, its radius in metres and its group's colour
void ball(int index, const Vec3& centre, float radius_m, Colour colour);
// the same slot as a TUBE from a to b, this thick: one ball stretched along the line (2026-12-17, b264)
void tube(int index, const Vec3& a, const Vec3& b, float radius_m, Colour colour);
// 2026-12-18 (RE8-181, Tefa: "a colour picker to these spheres"): this frame, the slot in its OWN colour (red, green,
// blue 0..1) instead of its group's; asked after ball() / tube(). The groups' colours are colours.txt's (the app's
// colour picker writes it; one line "r g b" a group in Colour's order, read again within half a second of a change).
void ball_rgb(int index, float r, float g, float b);
// the slot to ask for a zone's sphere: its solid one, or its see-through twin when `see_through` (slots 0..7 only)
inline int ball_slot(int solid_slot, bool see_through) { return see_through && solid_slot >= 0 && solid_slot < THRU_COUNT ? THRU_FIRST + solid_slot : solid_slot; }

// THE SECOND MAGAZINE of the gun in hand. want_mag_copy(): called every frame a part may need it soon (the copy is
// made once per gun, in the background of play); mag_copy(): asked every frame it should show, the magazine's place
// and turn in the world and how many rounds it holds (0 = the empty look).
// 2026-12-22 (RE8-222, floormag.h): which = 1 is a SECOND copy per gun, the magazine lying on the floor; it is made after
// the hand's, stays drawn with another gun in hand (its look as last set), and is asked by its own gun object.
// 2026-12-26 (RE8-296, shells.h): which = 2 is the SECOND SHELL in the hand, a shotgun's second copy, made after the first
void want_mag_copy(int which = 0);
bool mag_copy_ready(int which = 0);
void mag_copy(const Vec3& position, const Quat& rotation, int rounds, int which = 0, MO* gun_object = nullptr);

} // namespace vr8::pool
