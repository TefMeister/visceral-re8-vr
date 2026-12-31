// fingersettings.h -- rebuild 2 (2026-12-17, RE8-164 stage 2; design: modding-notes/2026-12-16d-finger-collision-design.md,
// "The stages", 2): THE FINGER SHAPES' NUMBERS, IN ONE TABLE.
//
// Tefa, 2026-12-16 on b246 / b249: the thumb "a bit too stiff, but this is the stuff i really want to fine tune and dial
// myself on the monitor"; the other fingers "bend just a little too far but i want to tune that myself".
// Tefa, 2026-12-17 (question 13): "the area where the "touch" actually happens. so i could mark the area that collides and
// also set the proximity of the area, the one that is 2mm right now, some areas might need more and some less of a gap.
// proximity where things start being checked, i think it needs to be increased to 1m, becuase it might happen that a
// stretched hand out in front needs to collide with the tip of the weapon". So every shape kind has its OWN air (the gap
// a bent finger keeps before it runs back; where two shapes meet, the larger of their two airs counts) and the reach is
// a setting, 1 m.
//
// The file is fingerwall.txt in the mod's data folder: ONE line of numbers in TABLE's order (mm, degrees, cm), read by
// fingerwall.cpp twice a second. gamevalues.cpp hands each number to the MCP Game Bridge as collide.<name> (metres for a
// length, degrees for a turn), so Enhanced VR Presence's Collision tab makes a slider for it by itself from the tags in
// the help sentence ([m lo..hi], [deg lo..hi], [kept]). Each number is clamped to lo..hi by both readers. The fallbacks
// are b249's numbers (fingerwall.cpp's SIZES, BEND_MAX and BEND.air_mm before this file; the reach 0.6 m became 1 m on
// Tefa's word), so a missing file changes nothing but the reach.
#pragma once

namespace vr8::fingersettings {

enum Index : int {
    KNUCKLE_MM = 0, MIDDLE_MM, TIP_MM, THUMB_MM, PALM_MM, FOREARM_MM,          // the six shape kinds' radii
    BEND_MAX_DEG, THUMB_BEND_MAX_DEG,
    KNUCKLE_AIR_MM, MIDDLE_AIR_MM, TIP_AIR_MM, THUMB_AIR_MM, PALM_AIR_MM, FOREARM_AIR_MM,   // each kind's own air, same order
    REACH_CM,
    SHOW,                                                                      // 1 = the finger shapes are drawn
    GUN_FINGERS, GUN_AIR_MM,                                                   // 2026-12-19 (RE8-199): the left fingers meet the gun's shapes
    SPREAD_MAX_DEG,                                                            // 2026-12-31 (RE8-170): how far a finger gives way SIDEWAYS
    COUNT
};
constexpr int KINDS = 6;   // the radii and the airs share this order: knuckle, middle, tip, thumb, palm, forearm

enum class Unit : int { MM, DEG, CM, PLAIN };

struct Setting {
    const char* bridge_name;   // collide.<...>
    float fallback, lo, hi;    // in the file's units
    Unit unit;                 // MM and CM go to the bridge in metres, DEG as it is
    const char* help;          // the Collision tab's row: its name is the sentence up to the colon
};

constexpr const wchar_t* FILE_NAME = L"fingerwall.txt";
constexpr float FILE_EVERY_S = 0.5f;

constexpr Setting TABLE[COUNT] = {
    {"collide.finger_knuckle", 10.0f, 3.0f, 25.0f, Unit::MM, "finger knuckle bones: the radius of each finger's first bone [m 0.003..0.025] [kept]"},
    {"collide.finger_middle", 9.0f, 3.0f, 25.0f, Unit::MM, "finger middle bones: the radius of each finger's second bone [m 0.003..0.025] [kept]"},
    {"collide.finger_tip", 8.0f, 3.0f, 25.0f, Unit::MM, "finger tips: the radius of each finger's last bone and tip [m 0.003..0.025] [kept]"},
    {"collide.thumb", 11.0f, 3.0f, 25.0f, Unit::MM, "thumb: the radius of the thumb's three bones [m 0.003..0.025] [kept]"},
    {"collide.finger_palm", 30.0f, 5.0f, 50.0f, Unit::MM, "finger palm: the radius of the palm's tube, wrist to the middle knuckle [m 0.005..0.05] [kept]"},
    {"collide.finger_forearm", 40.0f, 10.0f, 60.0f, Unit::MM, "finger forearm: the radius of the forearm's tube the other hand's fingers meet [m 0.01..0.06] [kept]"},
    {"collide.bend_max", 50.0f, 0.0f, 90.0f, Unit::DEG, "finger bend: how far a finger may give way, degrees [deg 0..90] [kept]"},
    {"collide.thumb_bend_max", 12.0f, 0.0f, 60.0f, Unit::DEG, "thumb bend: how far the thumb may give way, degrees [deg 0..60] [kept]"},
    {"collide.air_knuckle", 2.0f, 0.0f, 15.0f, Unit::MM, "knuckle air: the gap kept at a finger's first bone before a bent finger runs back [m 0..0.015] [kept]"},
    {"collide.air_middle", 2.0f, 0.0f, 15.0f, Unit::MM, "middle air: the gap kept at a finger's second bone [m 0..0.015] [kept]"},
    {"collide.air_tip", 2.0f, 0.0f, 15.0f, Unit::MM, "tip air: the gap kept at a finger's last bone and tip [m 0..0.015] [kept]"},
    {"collide.air_thumb", 2.0f, 0.0f, 15.0f, Unit::MM, "thumb air: the gap kept at the thumb's bones [m 0..0.015] [kept]"},
    {"collide.air_palm", 2.0f, 0.0f, 15.0f, Unit::MM, "palm air: the gap kept at the palm's tube [m 0..0.015] [kept]"},
    {"collide.air_forearm", 2.0f, 0.0f, 15.0f, Unit::MM, "forearm air: the gap kept at the forearm's tube [m 0..0.015] [kept]"},
    {"collide.reach", 100.0f, 30.0f, 150.0f, Unit::CM, "finger reach: hands further apart than this are not checked, metres [m 0.3..1.5] [kept]"},
    // 2026-12-17 (b260): the finger shapes' own show switch, apart from the hand wall's grey balls (which hide them)
    {"collide.show_fingers", 0.0f, 0.0f, 1.0f, Unit::PLAIN, "show the finger shapes: 1 = every finger bone, the palm and the forearm are drawn as pink balls over the skin [switch] [kept]"},
    // 2026-12-19 (RE8-199, Tefa: "the hand is always touching the weapon ... but not clipping through"): the LEFT hand's
    // fingers meet the gun's own collision shapes (gunshapes.json) as they meet the other hand; the air against the gun
    // is its own (the finger rests on the metal), not the finger's
    {"collide.gun_fingers", 1.0f, 0.0f, 1.0f, Unit::PLAIN, "fingers meet the gun: 1 = the left hand's fingers stop on the gun's collision shapes [switch] [kept]"},
    {"collide.air_gun", 0.5f, 0.0f, 10.0f, Unit::MM, "gun air: the gap a finger keeps from the gun's shapes [m 0..0.01] [kept]"},
    {"collide.spread_max", 15.0f, 0.0f, 25.0f, Unit::DEG, "finger spread: how far a finger may give way sideways, degrees; 0 = fingers only curl [deg 0..25] [kept]"},
};

} // namespace vr8::fingersettings
