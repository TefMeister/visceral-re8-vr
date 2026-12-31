// spreadtest.cpp -- the shipped src/spreadmath.h (RE8-170: fingers give way sideways) with two hands made of plain numbers, no game.
// The hands here are built from their knuckles outward with the spread and the bend turned in, the way the game's joints are, and
// both answer each other every frame through the shipped sums only.
#include "../src/spreadmath.h"
#include <cstdio>
#include <initializer_list>

using namespace vr8::spreadmath;
static int n = 0, bad = 0;
static bool near(float a, float b, float tol) { return std::fabs(a - b) < tol; }
static void is(bool ok, const char* what) { ++n; if (!ok) { ++bad; std::printf("FAIL %s\n", what); } }
static V turn(V v, V axis, float deg) {            // about a unit axis (Rodrigues)
    const float a = deg * 3.14159265f / 180.0f, c = std::cos(a), s = std::sin(a);
    const V x = cross(axis, v);
    return v * c + x * s + axis * (dot(axis, v) * (1.0f - c));
}
static const Sizes SIZES{0.010f, 0.009f, 0.008f, 0.011f, 0.010f, 0.010f};
static const Airs AIRS{0.002f, 0.002f, 0.002f, 0.002f, 0.002f, 0.002f};

// a hand: the wrist, the way it points, the palm's up; fingers side by side, index first, `right` = toward the little finger
struct Toy {
    V wrist, ahead, up; bool mirrored = false;
    float curl[FINGERS]{};                          // the pose's own bend, all three bones
    float pitch_m = 0.021f;                         // knuckle to knuckle
    Hand spread; float bend[FINGERS]{};
    V right() const { const V r = cross(ahead, up); return mirrored ? r * -1.0f : r; }
    void draw(Arm& arm, Side& side) const {
        V j[FINGERS][BONES];
        const V r = right();
        for (int f = 0; f < FINGERS; ++f) {
            const bool thumb = f == FINGERS - 1;
            const V base = wrist + ahead * (thumb ? 0.03f : 0.09f) + r * (thumb ? -0.05f : pitch_m * ((float)f - 1.5f));
            const V hinge = r;                      // the bend's line: across the palm
            V bone = turn(ahead, hinge, -(curl[f] + bend[f]));   // the finger's own frame: bent first ...
            const V sq = turn(up, hinge, -(curl[f] + bend[f]));
            // the spread's line, turned so that plus goes toward the little finger
            V line = sq;
            if (dot(cross(line, bone), r) < 0.0f) line = line * -1.0f;
            bone = turn(bone, line, spread.s[f]);                 // ... then spread, about its own square line
            j[f][0] = base;
            j[f][1] = base + bone * 0.042f;
            const V hinge2 = turn(hinge, line, spread.s[f]);
            const V b2 = turn(bone, hinge2, -(curl[f] + bend[f]) * 0.8f);
            j[f][2] = j[f][1] + b2 * 0.026f;
            side.line[f] = {base, line};
            side.straight[f] = dot(turn(ahead, hinge, -(curl[f] + bend[f])), ahead);
        }
        arm = build(j, wrist, wrist - ahead * 0.27f, SIZES, AIRS);
    }
    float widest() const { float w = 0; for (int f = 0; f < FOUR; ++f) w = std::fmax(w, std::fabs(spread.s[f])); return w; }
};
struct Run { float worst_step = 0, end_step = 0; int swings = 0; };
// both hands answer each other for `frames`; the way the second one moves is the caller's
template <class Move> static Run play(Toy& a, Toy& b, int frames, bool b_may, Move move) {
    Run r; float last[2][FINGERS]{}, was[2][FINGERS]{};
    for (int f = 0; f < FINGERS; ++f) { was[0][f] = a.spread.s[f]; was[1][f] = b.spread.s[f]; }
    for (int i = 0; i < frames; ++i) {
        move(b, i);
        Arm aa, bb; Side sa, sb;
        a.draw(aa, sa); b.draw(bb, sb);
        a.spread.step(aa, bb, sa, 15.0f, 12.0f);
        if (b_may) b.spread.step(bb, aa, sb, 15.0f, 12.0f); else b.spread.rest();
        float step = 0;
        for (int f = 0; f < FINGERS; ++f)
            for (int h = 0; h < 2; ++h) {
                const float v = (h ? b : a).spread.s[f], d = v - was[h][f];
                step = std::fmax(step, std::fabs(d));
                if (d * last[h][f] < 0.0f && std::fabs(d) > 1.0f && std::fabs(last[h][f]) > 1.0f) ++r.swings;   // the twitch Tefa saw on b246: a degree one way, a degree back
                last[h][f] = d; was[h][f] = v;
            }
        r.worst_step = std::fmax(r.worst_step, step);
        r.end_step = step;
    }
    return r;
}
static float gap_now(const Toy& a, const Toy& b, int f) { Arm x, y; Side s; a.draw(x, s); b.draw(y, s); return measure(x, y).gap[f] * 1000.0f; }
static Toy flat(bool mirrored = false) { Toy t; t.wrist = {0, 0, 0}; t.ahead = {1, 0, 0}; t.up = {0, 1, 0}; t.mirrored = mirrored; return t; }
// a second hand standing on its fingertips over the first: only its index finger reaches down, the others are curled away
static Toy poker(float along_x, float across_z, float down) {
    Toy t; t.wrist = {along_x, 0.20f - down, across_z}; t.ahead = {0, -1, 0}; t.up = {1, 0, 0};
    const V r = t.right();                          // put the INDEX finger's knuckle over the spot
    t.wrist = t.wrist + r * (t.pitch_m * 1.5f);
    for (int f = 1; f < FINGERS; ++f) t.curl[f] = 85.0f;
    return t;
}

int main() {
    const float KNUCKLES = 0.021f;
    auto still = [](Toy&, int) {};
    // which side of the first hand is which: its little finger is at `right`
    const float side_z = flat().right().z;

    for (bool mirrored : {false, true}) {
        const float zs = flat(mirrored).right().z;   // + or - : where the little finger is
        // 1. a finger pushed down between the index and the middle finger, 5 cm out from the knuckles: they part
        Toy h = flat(mirrored), p = poker(0.09f + 0.050f, -KNUCKLES * 1.0f * zs, 0.040f);
        const float before = gap_now(h, p, 0);
        const Run r = play(h, p, 200, false, still);
        std::printf("  %s: %.1f -> %.1f mm, spreads %.1f %.1f %.1f %.1f thumb %.1f, last step %.3f, swings %d\n", mirrored ? "left" : "right", before, gap_now(h, p, 0), h.spread.s[0], h.spread.s[1], h.spread.s[2], h.spread.s[3], h.spread.s[4], r.end_step, r.swings);
        is(before < -5.0f, "the finger starts inside the other two");
        is(h.spread.s[0] < -3.0f && h.spread.s[1] > 3.0f, mirrored ? "between index and middle: they part (left hand)" : "between index and middle: they part (right hand)");
        is(r.swings == 0 && r.end_step < 0.01f, "they come to rest and do not swing");
        is(gap_now(h, p, 0) > before + 4.0f, "and it is less inside than before");
        is(h.spread.s[2] >= h.spread.s[1] - 0.6f - 90.0f && h.spread.s[2] > 0.5f, "the ring finger is taken along by the middle one");
        // 2. the finger lifted away again: everything runs back to nothing
        const Run b = play(h, p, 200, false, [](Toy& t, int) { t.wrist.y += 0.002f; });
        std::printf("  taken away: widest %.2f, gap %.0f mm, worst step %.2f\n", h.widest(), gap_now(h, p, 0), b.worst_step);
        is(h.widest() == 0.0f && b.worst_step <= 3.01f, "taken away: the fingers close again, never faster than 3 degrees a frame");
    }
    {   // 3. from the side against the index finger: index and its neighbours lean away, toward the little finger, none crosses another
        Toy h = flat(), p = poker(0.09f + 0.050f, -(KNUCKLES * 1.5f + 0.012f) * side_z, 0.040f);
        const Run r = play(h, p, 200, false, still);
        std::printf("  from the side: spreads %.1f %.1f %.1f %.1f, gap %.1f\n", h.spread.s[0], h.spread.s[1], h.spread.s[2], h.spread.s[3], gap_now(h, p, 0));
        is(h.spread.s[0] > 1.0f && h.spread.s[1] > 0.0f, "pushed from the thumb's side: the index leans on the middle finger");
        is(h.spread.s[0] <= h.spread.s[1] + 6.0f && r.swings == 0, "and takes it along");
    }
    {   // 4. from straight above onto the middle finger: that is the bend's, not the spread's
        Toy h = flat(), p = poker(0.09f + 0.045f, -KNUCKLES * 0.5f * side_z, 0.011f);
        play(h, p, 60, false, still);
        is(std::fabs(h.spread.s[1]) < 1.0f, "from above: no spread");
    }
    {   // 5. a fist hardly spreads
        Toy h = flat(); for (float& c : h.curl) c = 80.0f;
        Arm a; Side s; h.draw(a, s);
        is(limit_of(15.0f, s.straight[0]) < 15.0f * 0.3f && limit_of(15.0f, 1.0f) == 15.0f, "a curled finger spreads far less");
    }
    {   // 6. two open hands pushed into each other finger between finger, BOTH answering: no swing, no jump
        Toy h = flat(), p = flat(true);
        p.wrist = {0.26f, 0.004f, KNUCKLES * 0.5f}; p.ahead = {-1, 0, 0};
        const Run r = play(h, p, 400, true, [](Toy& t, int i) { if (i < 200) t.wrist.x -= 0.0004f; });
        is(r.worst_step <= 3.01f && r.swings == 0, "hands folded into each other: no jump, no twitch");
        is(h.widest() > 1.0f && p.widest() > 1.0f, "both hands' fingers part");
        is(r.end_step < 0.05f, "and then they lie still");
    }
    {   // 7. a finger dragged slowly right across all four: never a swing between two answers
        Toy h = flat(), p = poker(0.09f + 0.050f, -0.05f, 0.040f);
        const Run r = play(h, p, 700, false, [](Toy& t, int) { t.wrist.z += 0.00015f; });
        is(r.worst_step <= 6.1f, "dragged across the fingers: no jump");
        std::printf("  dragged across: %d swings over a degree, the worst step %.2f degrees\n", r.swings, r.worst_step);
        is(r.swings <= 4, "dragged across: no trembling (one change of side a finger at most)");
    }
    {   // 8. the neighbour rule by itself
        float s[FOUR] = {10, 0, 0, 0}; const float lim[FOUR] = {15, 15, 15, 15};
        Between free[3]{{0}, {0}, {0}}; bool touched[FOUR] = {true, false, false, false};
        keep_apart(s, free, touched, lim);
        is(near(s[0], 10, 0.05f) && s[1] == s[0] && s[2] == s[0] && s[3] == s[0], "touching fingers go together, all in one frame");
        float s2[FOUR] = {10, 0, 0, 0}; free[0].free_deg = 4; free[1].free_deg = 3; free[2].free_deg = 90;
        keep_apart(s2, free, touched, lim);
        is(near(s2[0], 10, 0.05f) && near(s2[1], 6, 0.05f) && near(s2[2], 3, 0.05f) && s2[3] == 0, "the room between them is used up first");
        float s3[FOUR] = {15, 0, 0, 0}; const float small[FOUR] = {15, 4, 4, 4}; free[0] = free[1] = free[2] = {0};
        keep_apart(s3, free, touched, small);
        is(s3[1] == 4 && s3[0] == 4, "a neighbour at its limit stops the one that pushes");
        float s4[FOUR] = {-8, 8, 8, 8}; bool two[FOUR] = {true, true, false, false};
        keep_apart(s4, free, two, lim);
        is(s4[0] == -8 && s4[1] == 8, "fingers that part are left alone");
    }
    {   // 9. a finger that is not there takes nobody along
        Toy h = flat(); Arm a; Side s; h.draw(a, s); a.gone[2] = true;
        is(between(a, 1, 0).free_deg == 90.0f && between(a, 2, 0).free_deg == 90.0f, "the bitten-off fingers count for nothing");
    }
    std::printf("spreadtest: %d checks, %d failed\n", n, bad);
    return bad ? 1 : 0;
}
