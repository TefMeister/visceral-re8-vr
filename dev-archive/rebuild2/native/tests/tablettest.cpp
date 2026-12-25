// tablettest.cpp -- the shipped rule of picking a weapon tablet (src/tabletmath.h), played through by hand. No game.
#include "../src/tabletmath.h"
#include <cstdio>
#include <initializer_list>
#include <limits>

using namespace vr8::tabletmath;
static int fails = 0, checks = 0;
static void check(bool ok, const char* what) { ++checks; if (!ok) { std::printf("FAIL %s\n", what); ++fails; } }

// the shipped picking with the cards where tablets.cpp puts them: `gap_x` and `gap_y` cm between two
struct Cards {
    Place at[MOST] = {};
    int n = 0;
    Cards(Layout l, float gap_x, float gap_y) : n(cards(l)) { for (int i = 0; i < n; ++i) at[i] = {places(l)[i].across * gap_x, places(l)[i].up * gap_y}; }
};
struct Hand : Pick {
    const Cards& c;
    explicit Hand(const Cards& cards) : c(cards) {}
    bool step(float across, float up, const bool* can) { return Pick::step(across, up, c.at, c.n, can); }
};

static void eight(Layout l, float gx, float gy, const char* what) {
    const Cards c(l, gx, gy);
    const bool all[MOST] = {true, true, true, true, true, true, true, true};
    char say[160];
    for (int i = 0; i < c.n; ++i) {
        // the hand goes straight at the card: lit from DEAD_CM on, whichever card it is
        const float far_ = std::sqrt(c.at[i].across * c.at[i].across + c.at[i].up * c.at[i].up);
        for (float cm : {4.1f, 7.0f, 12.0f, 30.0f}) {
            Hand h(c);
            h.step(c.at[i].across / far_ * cm, c.at[i].up / far_ * cm, all);
            std::snprintf(say, sizeof say, "%s: %.1f cm towards card %d lights it (lit %d)", what, cm, i, h.lit);
            check(h.lit == i, say);
        }
        // ... with an unsteady aim too: 10 degrees off to either side
        for (float off : {-0.1745f, 0.1745f}) {
            Hand h(c);
            const float a = std::atan2(c.at[i].up, c.at[i].across) + off;
            h.step(std::cos(a) * 8.0f, std::sin(a) * 8.0f, all);
            std::snprintf(say, sizeof say, "%s: 10 degrees beside card %d still lights it (lit %d)", what, i, h.lit);
            check(h.lit == i, say);
        }
        bool but[MOST];
        for (int k = 0; k < MOST; ++k) but[k] = k != i;
        Hand h(c);
        check(!h.step(c.at[i].across, c.at[i].up, but) && h.lit == -1, "a card with nothing behind it is not lit, nor a neighbour for it");
        for (int k = i + 1; k < c.n; ++k)   // no two on one another: 10.5 x 14 cm cards, the lit one 15 % bigger
            check(std::fabs(c.at[i].across - c.at[k].across) >= 10.5f * 1.075f || std::fabs(c.at[i].up - c.at[k].up) >= 14.0f * 1.075f, "two cards do not cover one another, the lit one neither");
    }
    // the hand going all the way round at 8 cm: every card lit once, no flicker
    Hand h(c);
    int changes = 0, seen[MOST] = {};
    for (int d = 0; d < 3600; ++d) {
        const float a = (d * 0.1f + 0.05f) * 3.14159265f / 180.0f, shake = (d % 2) ? 0.3f : -0.3f;   // a hand that trembles 3 mm
        if (h.step(std::cos(a) * 8.0f - std::sin(a) * shake, std::sin(a) * 8.0f + std::cos(a) * shake, all)) ++changes;
        if (h.lit >= 0) ++seen[h.lit];
    }
    int unseen = 0;
    for (int i = 0; i < c.n; ++i) unseen += seen[i] == 0;
    std::snprintf(say, sizeof say, "%s: once round: %d changes for %d cards, %d never lit", what, changes, c.n, unseen);
    check(unseen == 0 && changes == c.n + 1, say);   // (+ 1: the first card again at the end, or the first lighting)
}

int main() {
    const Cards four(Layout::FOUR, 16.0f, 16.0f * 1.4f);
    const bool all[4] = {true, true, true, true}, no_hip[4] = {true, false, true, true};
    Hand p(four);
    check(!p.step(0, 0, all) && p.lit == -1, "the hold begins: nothing lit");
    check(!p.step(2.7f, 2.7f, all) && p.lit == -1, "3.8 cm away: still nothing");
    check(p.step(3, 3, all) && p.lit == 0, "up and right: the right shoulder's");
    check(!p.step(3, 3, all), "standing there: no second change");
    check(!p.step(2.3f, 2.3f, all) && p.lit == 0, "3.3 cm: a lit one stays lit");
    check(p.step(1.5f, 1.5f, all) && p.lit == -1, "back in the middle: none");
    check(p.step(5, -4, all) && p.lit == 1, "down and right: the right hip's");
    check(!p.step(5, 0.8f, all) && p.lit == 1, "0.8 cm over the line: it stays");
    check(p.step(5, 1.2f, all) && p.lit == 0, "1.2 cm over: the neighbour");
    check(p.step(-5, -5, all) && p.lit == 2, "down and left: the left hip's");
    check(p.step(-5, 5, all) && p.lit == 3, "up and left: the left shoulder's");
    check(p.step(5, -5, no_hip) && p.lit == -1, "a tablet with no weapon is not lit");
    check(p.step(5, 5, no_hip) && p.lit == 0, "its neighbour is");
    check(p.step(std::numeric_limits<float>::quiet_NaN(), 5, all) && p.lit == -1, "a hand that is not there lights nothing");
    p.step(6, 6, all);
    check(p.step(6, 6, no_hip) == false && p.lit == 0, "another slot going empty changes nothing");
    eight(Layout::RING, 13.0f, 17.0f, "ring");
    eight(Layout::ROWS, 13.0f, 17.0f, "rows");
    for (int s = 0; s < GUNS; ++s) check(RING[s].across * FOUR[s].across > 0 && RING[s].up * FOUR[s].up > 0 && ROWS[s].across * FOUR[s].across > 0 && ROWS[s].up * FOUR[s].up > 0, "the guns stay on their own sides");
    {
        Hand h(four);
        h.lit = 6;
        check(h.step(6, 6, all) && h.lit == -1, "a card lit from a longer list goes out when there are only four");
    }
    const bool none[4] = {};
    check(p.step(6, 6, none) && p.lit == -1, "the lit slot going empty puts it out");
    std::printf("tablettest: %d checks, %d failed\n", checks, fails);
    return fails ? 1 : 0;
}
