// zoneshape.h -- rebuild 2 (2027-01-01, RE8-370 + RE8-369): A ZONE SHAPED WITH NODES, and THE GRIP ANIMATION ZONE, out of zones.json.
//
// Tefa, 2027-01-01: "shape it how i want to, make a 3d star if i wanted to shape it with nodes that can be added or removed. same
// shaping tech would be great for all zones we use in all games"; and "a zone i can shape on the moving part as well and that zone to
// be different from the grip zone - it's centre would always be in the middle of the moving part ... once it reaches the outer edge of -
// lets call it grip animation zone for now - it gracefully and naturally gets placed on the slide".
//
// THE MATHS IS NOT OURS TO WRITE AGAIN: evp_half_shapes.h is Enhanced VR Presence's shared game half's file, lifted whole (its
// Shape: Holds, Distance, Edge, Depth). This file only READS a row's two shapes, by the shared half's own rules (its ReadShape in
// evp_half_read.h, rule for rule), so one zones.json means the same thing in every game:
//   "nodes": [ {"x","y","z","r"} ... ], "links": [ [0,1], ... ]     the GRIP ZONE, about the row's middle: inside = Shape::Holds
//   "anim":  [ ... ],                   "anim_links": [ ... ]       the GRIP ANIMATION ZONE, about the middle of the row's PART:
//                                                                   Shape::Depth there plays HAND APPROACH (approach.h)
// Metres, the gun's own axes (+x LEFT, y up, z forward), the row's own x y z r beside them. The gun's own row over "default"'s, a
// whole list at a time (as the shared half: a gun that names nodes replaces "default"'s nodes).
// A ROW WITH NEITHER KEY IS NOT TOUCHED BY ANY OF THIS: of() hands back nothing and leftgrip.cpp runs the sums it always ran (the
// sphere, or the stretched zone by "len" / "axis"). tests/zoneshapetest.cpp proves both halves: the lifted maths gives today's
// verdict for a sphere and a stretched zone at every point tried, and a file with no nodes reads as "nothing".
// No game in this file.
#pragma once
#include "evp_half_shapes.h"
#include "json_mini.h"

#include <algorithm>
#include <cmath>
#include <map>
#include <memory>
#include <string>
#include <vector>

namespace vr8::zoneshape {

struct Row {
    bool shaped = false;     // the row has nodes: its grip zone is `grip`
    evph::Shape grip;        // about the row's middle
    bool has_anim = false;   // the row has a grip animation zone
    evph::Shape anim;        // about the middle of the row's part
};
using Ptr = std::shared_ptr<const Row>;

constexpr double NODE_R_MIN_M = 0.002, NODE_R_UNSAID_M = 0.03;   // the shared half's own two numbers (ReadShape)

// one list of nodes and its links; false = the row has none (out is then left as it was)
inline bool read_shape(const json::Value* row, const char* nodes_key, const char* links_key, evph::Shape& out) {
    const json::Value* nodes = row != nullptr ? row->get(nodes_key) : nullptr;
    if (nodes == nullptr || nodes->kind != json::Value::ARR || nodes->arr.empty()) return false;
    evph::Shape s;
    for (const auto& n : nodes->arr) {
        if (n.kind != json::Value::OBJ || (int)s.nodes.size() >= evph::kNodesMax) continue;
        auto num = [&](const char* k, double unsaid) { const json::Value* v = n.get(k); return v != nullptr && v->kind == json::Value::NUM && std::isfinite(v->n) ? v->n : unsaid; };
        s.nodes.push_back({{num("x", 0), num("y", 0), num("z", 0)}, (std::max)(NODE_R_MIN_M, num("r", NODE_R_UNSAID_M))});
    }
    if (const json::Value* links = row->get(links_key); links != nullptr && links->kind == json::Value::ARR)
        for (const auto& l : links->arr) {
            if (l.kind != json::Value::ARR || l.arr.size() < 2 || l.arr[0].kind != json::Value::NUM || l.arr[1].kind != json::Value::NUM) continue;
            const int a = (int)l.arr[0].n, b = (int)l.arr[1].n;
            if (a >= 0 && b >= 0 && a != b && a < (int)s.nodes.size() && b < (int)s.nodes.size()) s.links.push_back({a, b});
        }
    if (s.nodes.empty()) return false;
    out = s;
    return true;
}

// one layer's say laid over what the row has so far
inline void read_layer(const json::Value* row, Row& into) {
    evph::Shape s;
    if (read_shape(row, "nodes", "links", s)) { into.grip = s; into.shaped = true; }
    if (read_shape(row, "anim", "anim_links", s)) { into.anim = s; into.has_anim = true; }
}

// a row's shapes: `names` are the rows to read (the magazine's under the high-capacity one's), `layers` the file's groups
// ("default", the gun's number), each the later over the earlier: leftgrip.cpp's own order for a row's numbers.
inline Row read_row(const json::Value& file, const std::vector<const char*>& layers, const std::vector<const char*>& names) {
    Row row;
    for (const char* name : names)
        for (const char* layer : layers) {
            const json::Value* group = file.get(layer);
            const json::Value* zv = group != nullptr ? group->get(name) : nullptr;
            if (zv != nullptr && zv->kind == json::Value::OBJ) read_layer(zv, row);
        }
    return row;
}

// ... kept per gun and row until the file is read again (forget()), so a frame builds no lists. Null = the row has neither shape.
inline std::map<std::string, Ptr>& kept() { static std::map<std::string, Ptr> m; return m; }
inline void forget() { kept().clear(); }
inline Ptr of(const json::Value& file, const std::vector<const char*>& layers, const std::vector<const char*>& names) {
    std::string key;
    for (const char* l : layers) { key += l; key += '/'; }
    for (const char* n : names) { key += '|'; key += n; }
    auto& all = kept();
    if (auto it = all.find(key); it != all.end()) return it->second;
    Row row = read_row(file, layers, names);
    Ptr p = row.shaped || row.has_anim ? std::make_shared<const Row>(std::move(row)) : nullptr;
    all[key] = p;
    return p;
}

// How far a point is from the shape's SPINE (its nodes' middles and its links' middle lines): what the nearest-zone rule compares
// between zones. For a sphere it is the distance to its middle, for a stretched zone the distance to its line: today's two numbers.
inline double spine(const evph::Shape& s, const evph::Vec3& p) {
    double best = 1e9;
    for (const auto& n : s.nodes) best = std::fmin(best, evph::Length(p - n.at));
    for (const auto& l : s.links) {
        const evph::Vec3 a = s.nodes[l.a].at, ab = s.nodes[l.b].at - a;
        const double len2 = evph::Dot(ab, ab);
        double t = len2 > 1e-12 ? evph::Dot(p - a, ab) / len2 : 0;
        t = t < 0 ? 0 : t > 1 ? 1 : t;
        best = std::fmin(best, evph::Length(p - (a + ab * t)));
    }
    return best;
}

// The one tube (or sphere, a == b) the game draws for a shaped zone: its first link, as thick as the thicker end; no link: its
// first node. (The window draws the whole shape: Enhanced VR Presence's picture beside the row.)
inline void drawn(const evph::Shape& s, evph::Vec3& a, evph::Vec3& b, double& r) {
    const int ia = s.links.empty() ? 0 : s.links[0].a, ib = s.links.empty() ? 0 : s.links[0].b;
    a = s.nodes[ia].at; b = s.nodes[ib].at;
    r = std::fmax(s.nodes[ia].r, s.nodes[ib].r);
}

// A row with no nodes as the shared half reads it (evp_half_read.h Merged): the sphere, or the stretched zone's two ends linked.
// Only the test and the state file's node count use it: the plugin's own sums for such a row are leftgrip.cpp's, untouched.
inline evph::Shape plain(double r, double len, int axis) {
    if (!(len > 0)) return evph::Ball(r);
    const evph::Vec3 half = axis == 0 ? evph::Vec3{len / 2, 0, 0} : axis == 1 ? evph::Vec3{0, len / 2, 0} : evph::Vec3{0, 0, len / 2};
    return evph::Sausage(half * -1.0, half, r);
}

} // namespace vr8::zoneshape
