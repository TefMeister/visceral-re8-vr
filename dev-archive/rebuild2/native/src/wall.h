// wall.h -- rebuild 2 (2026-12-02, RE8-104): THE HAND WALL, step 1: hands only.
//
// Tefa's idea (mod-ideas, "Hands, Ethan's body and the guns bump into each other"): invisible shapes on the forearms,
// hands, guns and magazine; his condition: the shapes must ride the hands exactly, every frame. Of the first run with
// nothing built (2026-12-01): "hands went through each other ... no friction".
//
// Step 1 (this file): a hand stops at the other hand and at the other forearm. The shapes and the sums are in
// wallmath.h (tested with no game by tests/walltest.cpp). Each picture, after praydog's layer has put the arms on the
// controllers: the two forearms are read, the sums say how far each hand must give way, and each hand that must is
// moved by exactly that much: its arm solver's target is moved and the arm solved again, through the joint writer.
// Nothing is remembered between pictures.
//
// WHEN IT STANDS DOWN (it then only measures): the left hand is on the gun or busy with a magazine (the hands belong
// together there); a controller is asleep; the hands are not the player's. With a gun in the right hand, hand against
// hand is not counted (the left hand must be able to come to the gun); the forearms still count, which is the first
// half of "a long gun can rest on the free wrist".
//
// THE TEST MODE: wall.txt in the data folder, read again every 2 s: "on hand_cm arm_cm palm_cm show":
//   on    1 = the wall pushes, 0 = it only measures and records
//   show  1 = the shapes are drawn as rows of spheres from the pool, WHERE THE HANDS END UP (the test ball is solid,
//         not see-through: it hides the hands; the pool has no see-through material yet)
// and the record: reframework/data/visceral_re8/walkrec/wall-<time>.csv, one line per picture while the shapes are
// within 15 cm of each other: the three gaps before the push, each hand's push, and THE RIDE: how far each wrist as
// DRAWN (read back after the joint writer) is from where the sums put it. The ride should be 0: it is the proof that
// the shapes sit on what is seen.
// Not built yet: the body, the gun's own shape, the magazine, the rest's steadier aim and its buzz, friction.
// Switch "wall" in off.txt. [compile-verified + the sums tested 2026-12-02; never run]
#pragma once

namespace vr8::wall {

void pose();          // PrepareRendering post, before jointwriter::flush()
void after_flush();   // right after the flush: the ride is measured, the record written
bool showing();       // 2026-12-17 (RE8-164 stage 2): wall.txt's SHOW THE SHAPES, which fingerwall.cpp draws by too

} // namespace vr8::wall
