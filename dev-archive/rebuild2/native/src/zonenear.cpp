// zonenear.cpp -- see zonenear.h
#include "zonenear.h"

#include "reload.h"
#include "spare.h"
#include "zoneshape.h"

#include <cstdio>

namespace vr8::zonenear {

namespace {
const leftgrip::ZoneNow* row_now(const std::string& key) {
    for (const auto& z : leftgrip::zones_now())
        if (z.key == key) return &z;
    return nullptr;
}
// the shape a hand comes INTO for a row and that shape's middle in the world (the shared half's NearShape); nullptr = a plain row
const evph::Shape* near_shape(const leftgrip::ZoneNow& z, Vec3& mid, const char*& what) {
    if (z.shape == nullptr) return nullptr;
    if (z.shape->has_anim) { mid = z.onpart ? z.anchor : z.centre; what = "anim"; return &z.shape->anim; }
    if (z.shape->shaped) { mid = z.centre; what = "grip"; return &z.shape->grip; }
    return nullptr;
}
bool is_mag(const std::string& key) { return key == "mag" || key == "mag-hc"; }
// the hand's spot word on a row: handpose.cpp's area names (the pose files are named by them)
const char* spot_of(const std::string& key) {
    if (key == "part") return "slide";
    if (key == "slide-left") return "slide from the left";
    if (is_mag(key)) return "magazine";
    if (key == "grip") return "front grip";
    return "";
}
} // namespace

std::string coming(const std::string& in_row, const Vec3& hand, float& depth, const char*& read_in) {
    Vec3 mid{};
    if (!in_row.empty()) {   // in a grip zone: that row, whatever else is near
        const leftgrip::ZoneNow* z = row_now(in_row);
        const evph::Shape* s = z != nullptr ? near_shape(*z, mid, read_in) : nullptr;
        if (s == nullptr) return {};
        depth = (float)s->Depth(local_of(hand, mid, z->gq));
        return in_row;
    }
    // in no grip zone: the rows that have an animation zone; of those whose zone the hand is in, the nearest middle (the nearest-zone
    // rule). What leftgrip.cpp rules out for a hold is ruled out here too: a row not fitted, a magazine that is out, a spare in the hand.
    if (spare::beside() && !leftgrip::app_has_hand()) return {};
    const bool mag_there = reload::mag_seated();
    std::string best;
    double best_d = 1e9;
    for (const auto& z : leftgrip::zones_now()) {
        if (z.shape == nullptr || !z.shape->has_anim || !z.fitted || (!mag_there && is_mag(z.key))) continue;
        const char* what = "";
        const evph::Shape* s = near_shape(z, mid, what);
        const evph::Vec3 l = local_of(hand, mid, z.gq);
        if (!s->Holds(l)) continue;
        const double d = evph::Length(l);
        if (d < best_d) { best_d = d; best = z.key; depth = (float)s->Depth(l); read_in = what; }
    }
    return best;
}

bool app_edge(const std::string& row, const Vec3& dir, Vec3& mid, float& edge_m) {
    const leftgrip::ZoneNow* z = row_now(row);
    const char* what = "";
    Vec3 m{};
    const evph::Shape* s = z != nullptr ? near_shape(*z, m, what) : nullptr;
    if (s == nullptr) return false;
    const Vec3 d = sides::fit(dir);
    const double edge = s->Edge({d.x, d.y, d.z});
    if (!(edge > 0.0005)) return false;   // the shape is not met on that line (it does not hold its own middle): the sphere's line
    mid = m;
    edge_m = (float)edge;
    return true;
}

std::string row_json(const leftgrip::ZoneNow& z) {
    if (z.key == "well") return {};
    const int nodes = z.shape != nullptr && z.shape->shaped ? (int)z.shape->grip.nodes.size() : z.len > 0.0f ? 2 : 1;
    char text[200];
    std::snprintf(text, sizeof text, ",\"nodes\":%d,\"anim\":%s,\"at\":[%.4f,%.4f,%.4f],\"onpart\":%s,\"spot\":\"%s\",\"side\":\"%s\"", nodes,
                  z.shape != nullptr && z.shape->has_anim ? "true" : "false", z.off.x, z.off.y, z.off.z, z.onpart ? "true" : "false",
                  spot_of(z.key), sides::work_hand().right() ? "r" : "l");
    return text;
}

} // namespace vr8::zonenear
