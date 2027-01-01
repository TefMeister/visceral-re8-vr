// zoneshapetest.cpp -- zones shaped with nodes and the grip animation zone (src/zoneshape.h, the lifted src/evp_half_shapes.h;
// RE8-370, RE8-369). No game. tools/build.sh runs it.
//   1. NOTHING MOVED FOR A ROW WITH NO NODES: leftgrip.cpp's own sums for a sphere and a stretched zone are written out again
//      here (not the shipped lines) and the lifted shape maths must give the same verdict and the same distance at every point
//      tried; and a zones.json with no "nodes" / "anim" reads as "nothing", so leftgrip.cpp never leaves its old path.
//   2. the reader: the gun's own list over "default"'s, the high-capacity magazine from the magazine's, bad links dropped,
//      the 32 node limit, the smallest thickness.
//   3. what the new shapes are for: a hand 7 cm along a two-node slide zone is held where the sphere does not reach, and the
//      depth in an animation zone runs 0 at its edge, a half half way, 1 at its middle.
#include "../src/zoneshape.h"

#include <cmath>
#include <cstdio>
#include <string>

using namespace vr8;

namespace {
int g_bad = 0, g_done = 0;
void check(bool ok, const char* what) { ++g_done; if (!ok) { ++g_bad; std::printf("zoneshapetest: FAILED: %s\n", what); } }
bool close_to(double a, double b, double by = 1e-6) { return std::fabs(a - b) <= by; }

// leftgrip.cpp's sum for a zone with no nodes, written out again: the distance from p to the line a..b (a point when a == b)
double old_dist(const evph::Vec3& p, double len, int axis) {
    evph::Vec3 a{0, 0, 0}, b{0, 0, 0};
    const double h = len * 0.5;
    if (axis == 0) { a.x = -h; b.x = h; } else if (axis == 1) { a.y = -h; b.y = h; } else { a.z = -h; b.z = h; }
    const double dx = b.x - a.x, dy = b.y - a.y, dz = b.z - a.z, dd = dx * dx + dy * dy + dz * dz;
    double t = dd > 1e-10 ? ((p.x - a.x) * dx + (p.y - a.y) * dy + (p.z - a.z) * dz) / dd : 0.0;
    t = t < 0.0 ? 0.0 : t > 1.0 ? 1.0 : t;
    const double ex = p.x - (a.x + dx * t), ey = p.y - (a.y + dy * t), ez = p.z - (a.z + dz * t);
    return std::sqrt(ex * ex + ey * ey + ez * ez);
}

json::Value parsed(const char* text) {
    json::Value v;
    check(json::parse(text, v), "the test's own zones.json text parses");
    return v;
}
} // namespace

int main() {
    // ---- 1. nothing moved for a row with no nodes ----
    {
        struct Case { double r, len; int axis; const char* what; };
        const Case cases[] = {{0.14, 0, 2, "the slide's 14 cm sphere"}, {0.046, 0, 2, "a small magazine sphere"}, {0.09, 0.13, 1, "the pistol grip's tall zone (F-726)"},
                              {0.05, 0.20, 2, "a zone stretched along the barrel"}, {0.03, 0.10, 0, "a zone stretched left to right"}};
        for (const Case& c : cases) {
            const evph::Shape s = zoneshape::plain(c.r, c.len, c.axis);
            int points = 0, same_verdict = 0, same_dist = 0, near_edge = 0;
            for (int ix = -8; ix <= 8; ++ix)
                for (int iy = -8; iy <= 8; ++iy)
                    for (int iz = -8; iz <= 8; ++iz) {
                        const evph::Vec3 p{ix * 0.0317, iy * 0.0291, iz * 0.0333};
                        const double d = old_dist(p, c.len, c.axis);
                        if (std::fabs(d - c.r) < 1e-7) { ++near_edge; continue; }   // on the surface to the last digit: either answer is right
                        ++points;
                        if ((d <= c.r) == s.Holds(p)) ++same_verdict;
                        if (close_to(d, zoneshape::spine(s, p), 1e-9) && close_to(d - c.r, s.Distance(p), 1e-9)) ++same_dist;
                    }
            char what[200];
            std::snprintf(what, sizeof what, "%s: the lifted maths gives today's inside / outside at all %d points tried", c.what, points);
            check(points > 4000 && same_verdict == points, what);
            std::snprintf(what, sizeof what, "%s: and today's distance (to the middle or the line, and to the surface)", c.what);
            check(same_dist == points, what);
        }
        // approach.cpp's depth in a plain sphere (1 - distance / size) is the shape's Depth
        const evph::Shape ball = evph::Ball(0.14);
        bool depth_same = true;
        for (int i = 0; i <= 20; ++i) {
            const double d = 0.14 * i / 20.0 * 0.999;
            if (!close_to(1.0 - d / 0.14, ball.Depth({d * 0.6, 0, d * 0.8}), 1e-4)) depth_same = false;
        }
        check(depth_same, "a sphere: the depth of the old sum (1 - distance / size) is the shape's own depth, edge to middle");
        // a file with no shape keys is "nothing": leftgrip.cpp stays on the sums it always ran
        const json::Value old_file = parsed("{\"default\":{\"slide\":{\"x\":0.01,\"y\":0.02,\"z\":0.03,\"r\":0.14,\"len\":0.2,\"axis\":\"z\",\"on\":true},\"mag\":{\"r\":0.12}},"
                                            "\"3046\":{\"slide\":{\"r\":0.1}},\"_visual\":{\"show\":false}}");
        zoneshape::forget();
        check(zoneshape::of(old_file, {"default", "3046"}, {"slide"}) == nullptr && zoneshape::of(old_file, {"default", "3046"}, {"mag", "mag-hc"}) == nullptr &&
              zoneshape::of(old_file, {"3046"}, {"grip"}) == nullptr, "a zones.json with no nodes and no animation zone: every row reads as 'no shape' (the old path)");
        const json::Value empty_lists = parsed("{\"default\":{\"slide\":{\"r\":0.14,\"nodes\":[],\"links\":[],\"anim\":[]}}}");
        zoneshape::forget();
        check(zoneshape::of(empty_lists, {"default", "3046"}, {"slide"}) == nullptr, "empty lists (the app removed the last node) are 'no shape' too");
    }

    // ---- 2. the reader ----
    {
        const json::Value file = parsed(
            "{\"default\":{\"slide\":{\"r\":0.05,\"nodes\":[{\"x\":0,\"y\":0,\"z\":-0.06,\"r\":0.02},{\"x\":0,\"y\":0,\"z\":0.06,\"r\":0.02}],\"links\":[[0,1]],"
            "\"anim\":[{\"x\":0,\"y\":0,\"z\":0,\"r\":0.10}],\"anim_links\":[]},"
            "\"mag\":{\"nodes\":[{\"x\":0,\"y\":-0.05,\"z\":0,\"r\":0.04}]}},"
            "\"3046\":{\"slide\":{\"nodes\":[{\"x\":0.01,\"y\":0,\"z\":0,\"r\":0.03},{\"z\":0.05},{\"z\":0.09,\"r\":0.0001}],\"links\":[[0,1],[1,2],[2,2],[0,7],[-1,0],\"x\"]},"
            "\"mag-hc\":{\"anim\":[{\"r\":0.2}]}}}");
        zoneshape::forget();
        const zoneshape::Ptr d = zoneshape::of(file, {"default", "9999"}, {"slide"});
        check(d != nullptr && d->shaped && d->grip.nodes.size() == 2 && d->grip.links.size() == 1 && d->has_anim && d->anim.nodes.size() == 1 && d->anim.links.empty(),
              "a gun with no rows of its own takes \"default\"'s nodes, link and animation zone");
        const zoneshape::Ptr g = zoneshape::of(file, {"default", "3046"}, {"slide"});
        check(g != nullptr && g->grip.nodes.size() == 3 && close_to(g->grip.nodes[0].at.x, 0.01) && close_to(g->grip.nodes[0].r, 0.03), "the gun's own nodes replace \"default\"'s whole");
        check(g != nullptr && g->grip.links.size() == 2, "of six links said, the two good ones are kept (a node linked to itself, a node that is not there, a word: dropped)");
        check(g != nullptr && close_to(g->grip.nodes[1].r, zoneshape::NODE_R_UNSAID_M) && close_to(g->grip.nodes[2].r, zoneshape::NODE_R_MIN_M) && close_to(g->grip.nodes[1].at.z, 0.05),
              "a node with no thickness said gets 3 cm, one said too thin gets 2 mm, a place not said is 0");
        check(g != nullptr && g->has_anim && close_to(g->anim.nodes[0].r, 0.10), "... and the gun keeps \"default\"'s animation zone when it names none of its own");
        const zoneshape::Ptr breech_gun = zoneshape::of(file, {"3046"}, {"slide"});
        check(breech_gun != nullptr && breech_gun->shaped && !breech_gun->has_anim, "a gun for which \"default\" does not count (one that opens to load) reads only its own rows");
        const zoneshape::Ptr hc = zoneshape::of(file, {"default", "3046"}, {"mag", "mag-hc"});
        check(hc != nullptr && hc->shaped && close_to(hc->grip.nodes[0].at.y, -0.05) && hc->has_anim && close_to(hc->anim.nodes[0].r, 0.2),
              "the high-capacity magazine starts from the magazine's shape, its own animation zone over it");
        check(zoneshape::of(file, {"default", "3046"}, {"slide"}).get() == g.get(), "asked again, the row's shape is the kept one (a frame builds no lists)");
        zoneshape::forget();
        check(zoneshape::of(file, {"default", "3046"}, {"slide"}).get() != g.get(), "... until the file is read again");
        std::string many = "{\"default\":{\"slide\":{\"nodes\":[";
        for (int i = 0; i < 40; ++i) many += std::string(i ? "," : "") + "{\"z\":" + std::to_string(i * 0.01) + "}";
        many += "]}}}";
        const json::Value big = parsed(many.c_str());
        zoneshape::forget();
        const zoneshape::Ptr b = zoneshape::of(big, {"default"}, {"slide"});
        check(b != nullptr && (int)b->grip.nodes.size() == evph::kNodesMax, "40 nodes said: the first 32 are taken (the shared half's limit)");
    }

    // ---- 3. what the shapes are for (the numbers of docs/SHARED-HALF.md section 3) ----
    {
        const evph::Shape slide = evph::Sausage({0, 0, -0.06}, {0, 0, 0.06}, 0.02), ball = evph::Ball(0.02);
        check(slide.Holds({0, 0, 0.07}) && !ball.Holds({0, 0, 0.07}), "a hand 7 cm along a two-node slide zone is held; a sphere as thick does not reach it");
        check(!slide.Holds({0.07, 0, 0}), "a hand 7 cm BESIDE that slide zone is not in it");
        const evph::Shape anim = evph::Ball(0.10);
        check(close_to(anim.Depth({0.07, 0, 0}), 0.3, 1e-3) && anim.Depth({0.101, 0, 0}) == 0 && close_to(anim.Depth({0.05, 0, 0}), 0.5, 1e-3) && anim.Depth({0, 0, 0}) == 1,
              "the animation zone's depth: 0 outside, 0.3 at 7 cm of 10, a half half way, 1 at the middle");
        // an animation zone that is itself a stretched shape: the depth only grows walking in along its arm
        const evph::Shape long_anim = evph::Sausage({0, 0, -0.10}, {0, 0, 0.10}, 0.05);
        double last = -1;
        bool grows = true;
        for (int i = 0; i <= 14; ++i) {
            const double depth = long_anim.Depth({0, 0, 0.149 - i * 0.0106});
            if (depth < last - 1e-6) grows = false;
            last = depth;
        }
        check(grows && last > 0.95, "a stretched animation zone: walking in along it the depth only grows, to 1 at the middle");
        // the tube the game draws for a shaped zone
        evph::Vec3 a, b;
        double r = 0;
        zoneshape::drawn(evph::Sausage({0, 0, -0.06}, {0, 0, 0.06}, 0.02), a, b, r);
        check(close_to(a.z, -0.06) && close_to(b.z, 0.06) && close_to(r, 0.02), "drawn in the game: the first link as a tube");
        evph::Shape lone = evph::Ball(0.03);
        lone.nodes[0].at = {0.01, 0.02, 0.03};
        zoneshape::drawn(lone, a, b, r);
        check(close_to(a.x, 0.01) && close_to(b.z, 0.03) && close_to(evph::Length(a - b), 0) && close_to(r, 0.03), "... and one node alone as a sphere where the node is");
        // the nearest-zone number of a shape with nodes of two thicknesses: to its spine, not to its surface
        evph::Shape taper = evph::Sausage({0, 0, 0}, {0, 0, 0.10}, 0.02);
        taper.nodes[1].r = 0.05;
        check(close_to(zoneshape::spine(taper, {0.03, 0, 0.05}), 0.03) && taper.Holds({0.03, 0, 0.05}) && !taper.Holds({0.03, 0, 0.0}),
              "a tapered zone: 3 cm off its line is inside at the thick half, outside at the thin end; the nearest-zone number is the 3 cm");
    }

    std::printf("zoneshapetest: %d checks, %d failed\n", g_done, g_bad);
    return g_bad == 0 ? 0 : 1;
}
