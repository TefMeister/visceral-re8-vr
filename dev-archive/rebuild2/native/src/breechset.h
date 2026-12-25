// breechset.h -- rebuild 2 (2026-12-25, RE8-224): the tuning numbers of the guns that open to load, by name. breech.txt in the
// data folder ("name value" a line, # a note) is read again within 2 s of a change, so a look is tuned with the game running;
// a name it does not have keeps the number here. breech.cpp and gateload.cpp read them.
#pragma once

namespace vr8::breechset {

enum Set : int {
    DRUM_DEG, DRUM_DOWN_CM, DRUM_S,            // the Handcannon's drum: how far it swings out, its hinge under its middle, the way there
    LOAD_X_CM, LOAD_Y_CM, LOAD_Z_CM, LOAD_S,   // the left hand while rounds go into it, moved from its hold on the drum
    BARREL_DEG, TOP_X_CM, TOP_Y_CM, TOP_Z_CM,  // the GM 79's barrel; where a hand takes it, from its joint
    LATCH_DEG, LATCH_S,                        // its latch
    NUDGE_CM,                                  // LG + LT and the hand this far down or up: the barrel goes the rest by itself
    BESIDE_X_CM, BESIDE_Y_CM, BESIDE_Z_CM,     // the spent case in the palm while the live grenade goes in, from the live one
    LID_DEG, LID_S,                            // the Wolfsbane's loading cover
    PALM_ALONG_CM, PALM_ACROSS_CM, PALM_OUT_CM, PALM_STEP_CM,   // both revolvers: the spare rounds' row in the palm, and one to the next
    PALM_LEFT_CM, PALM_MESS,                   // the bandaged left palm is thicker: this much further out; how untidy they lie (0 = a neat row)
    LEFT_X_CM, LEFT_Y_CM, LEFT_Z_CM,           // the left palm that carries it, from the drum's middle
    COVER_X_CM, COVER_Y_CM, COVER_Z_CM,        // the right hand's round, from the cover's joint
    HOLE_STEP,                                 // the hole the rounds go through: the chamber nearest the cover's joint, this many on
    TURN_S,                                    // the drum's one-chamber turn
    HAND_TURN_DEG,                             // ... and how far the left hand goes round with it before it eases back
    COUNT
};
float v(Set s);
void frame();   // UpdateBehavior pre

} // namespace vr8::breechset
