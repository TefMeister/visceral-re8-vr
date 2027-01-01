// zonenear.h -- rebuild 2 (2027-01-01, RE8-370 + RE8-369): the shaped zones' place in the game, and the shape a hand comes INTO.
//
// zoneshape.h reads a row's two shapes (nodes and links) and holds no game; leftgrip.cpp places each zone on the gun every frame
// (zones_now()). This part is what lies between: a point of the game world in a zone's own axes and back, which row a free hand is
// coming onto and how DEEP it is there, and what the state file says about a row's shape.
//
// THE GRIP ANIMATION ZONE (RE8-369) is Village's HAND APPROACH (approach.h, RE8-153) with the edge moved: approach.cpp played a
// row's move by how deep the hand is in the row's GRIP zone; where a row has an animation zone the depth is read in THAT shape,
// about the middle of the row's part, so the move starts further out and the hand is on its way before it reaches the grip zone.
// The files (tracks.json "near-<row>", the "ready at <spot>" poses), the app's button and its slider are the same.
//   a row with an animation zone   depth = Shape::Depth in it, about the part's joint (the slide's, the magazine's; the two-handed
//                                  grip has no part of its own: about the zone's middle); the hand need not be in the grip zone
//   a row with nodes, no such zone depth = Shape::Depth in the grip zone's shape
//   a row with neither             nothing here: approach.cpp's own sum, as before this file existed
// The point measured is the hand's CONTROLLER point (leftgrip::real_work_hand), as approach.cpp always measured depth: the drawn
// hand is what the move shifts, so measuring it would feed the shift back into itself.
#pragma once
#include "base.h"
#include "evp_half_shapes.h"
#include "leftgrip.h"
#include "sides.h"

#include <string>

namespace vr8::zonenear {

// a point of the game world in a zone's own axes (about `mid`, the gun's axes as the files have them), and back
inline evph::Vec3 local_of(const Vec3& p, const Vec3& mid, const Quat& gq) {
    const Vec3 l = sides::fit(rotate(conjugate(gq), p - mid));
    return {l.x, l.y, l.z};
}
inline Vec3 world_of(const evph::Vec3& l, const Vec3& mid, const Quat& gq) {
    return mid + rotate(gq, sides::fit(Vec3{(float)l.x, (float)l.y, (float)l.z}));
}

// The row a free hand is coming onto by a SHAPE, and how deep it is there (0 at the edge, 1 at the middle). `in_row` = the row
// whose grip zone the hand is in ("" = none), `hand` its controller point in the world. "" = no shape has a say: a row with
// neither nodes nor an animation zone (approach.cpp's own sum), or a hand in no zone at all. `read_in` says which shape it was.
std::string coming(const std::string& in_row, const Vec3& hand, float& depth, const char*& read_in);

// The app's HAND APPROACH on a row with a shape: the middle the hand walks to (the world) and how far out the shape's edge is
// from it along `dir` (unit, the gun's axes). False = a plain row: puppet.cpp's own line from the sphere's edge.
bool app_edge(const std::string& row, const Vec3& dir, Vec3& mid, float& edge_m);

// a row's extra keys for evp_state.json, as the shared game half says them (docs/SHARED-HALF.md in enhanced-vr-presence):
// ,"nodes":2,"anim":true,"at":[x,y,z],"onpart":true,"spot":"slide","side":"l"   ("" for the well: it is no zone of a hand)
std::string row_json(const leftgrip::ZoneNow& z);

} // namespace vr8::zonenear
