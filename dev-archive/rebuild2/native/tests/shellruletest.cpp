// shellruletest.cpp -- two shells per pouch grab (src/shellrules.h, RE8-296), every case. No game.
// Tefa 2026-12-26: "no LT presses, automatically loads 2 shells with hand animated to push in the shells".
// Every expected value is written out here by hand, never by asking the header twice.
#include "../src/shellrules.h"
#include <cmath>
#include <cstdio>

using namespace vr8::shellrules;
static int fails = 0, checks = 0;
static void check(bool ok, const char* what) { ++checks; if (!ok) { std::printf("FAIL %s\n", what); ++fails; } }
static bool near(float a, float b) { return std::fabs(a - b) < 0.02f; }

// rack.cpp's line, written out again: the pump comes due when a count of 0 becomes more than 0 (the first round into an empty gun)
static int pump_raises(const int* counts, int n) {
    int raised = 0;
    for (int i = 1; i < n; ++i) if (counts[i - 1] == 0 && counts[i] > 0) ++raised;
    return raised;
}

int main() {
    // ---- how many a grab takes
    check(grab_count(10, 0, 4, 0) == 2, "plenty carried, an empty gun: two");
    check(grab_count(1, 0, 4, 0) == 1, "only one carried: one");
    check(grab_count(10, 3, 4, 0) == 1, "room for one: one");
    check(grab_count(10, 4, 4, 0) == 0, "a full gun: none");
    check(grab_count(0, 0, 4, 0) == 0, "none carried: none");
    check(grab_count(10, 2, 4, 1) == 1, "room for two but one already on its way: one");
    check(grab_count(2, 0, 4, 1) == 1 && grab_count(1, 0, 4, 1) == 0, "the carried ones count the one on its way too");
    check(grab_count(-1, 0, 4, 0) == 1, "carried not known: the careful one");
    check(grab_count(10, 0, -1, 0) == 1 && grab_count(10, -1, 4, 0) == 1, "the gun's count not known: the careful one");
    for (int cap = 4; cap <= 8; cap += 4)
        for (int carried = 0; carried <= 5; ++carried)
            for (int loaded = 0; loaded <= cap; ++loaded)
                for (int pending = 0; pending <= 2; ++pending) {
                    const int n = grab_count(carried, loaded, cap, pending);
                    int most = 2;
                    if (carried - pending < most) most = carried - pending;
                    if (cap - loaded - pending < most) most = cap - loaded - pending;
                    if (most < 0) most = 0;
                    check(n == most, "the sweep: never above 2, the carried ones, the room; never below 0");
                }

    // ---- the sequence, slide 0.45 s, between 0.25 s
    const float S = 0.45f, B = 0.25f;
    {
        At a = at(0.0f, 2, S, B);
        check(a.phase == Phase::SLIDE && a.shell == 0 && near(a.k, 0.0f), "t 0: the first shell begins to slide");
        a = at(0.225f, 2, S, B);
        check(a.phase == Phase::SLIDE && a.shell == 0 && near(a.k, 0.5f), "t 0.225: half way in");
        a = at(0.46f, 2, S, B);
        check(a.phase == Phase::BETWEEN && a.shell == 0 && near(a.k, 0.04f), "t 0.46: between the two");
        a = at(0.575f, 2, S, B);
        check(a.phase == Phase::BETWEEN && near(a.k, 0.5f), "t 0.575: half way between");
        a = at(0.71f, 2, S, B);
        check(a.phase == Phase::SLIDE && a.shell == 1 && near(a.k, 0.02f), "t 0.71: the second shell begins to slide");
        a = at(1.14f, 2, S, B);
        check(a.phase == Phase::SLIDE && a.shell == 1 && a.k > 0.9f, "t 1.14: the second nearly in");
        a = at(1.16f, 2, S, B);
        check(a.phase == Phase::DONE, "t 1.16: done");
        a = at(99.0f, 2, S, B);
        check(a.phase == Phase::DONE, "much later: done");
    }
    check(at(0.44f, 1, S, B).phase == Phase::SLIDE && at(0.46f, 1, S, B).phase == Phase::DONE, "one shell: slide, then done, nothing between");
    check(at(0.2f, 0, S, B).phase == Phase::DONE && at(-1.0f, 2, S, B).phase == Phase::DONE && at(0.2f, 2, 0.0f, B).phase == Phase::DONE, "nothing in the hand, a time before the start, a slide of no length: done (no division by zero)");
    {
        bool between = false;
        for (float t = 0.0f; t < 1.2f; t += 0.005f) between = between || at(t, 2, S, 0.0f).phase == Phase::BETWEEN;
        check(!between && at(0.5f, 2, S, 0.0f).phase == Phase::SLIDE && at(0.5f, 2, S, 0.0f).shell == 1, "no time between: slide, slide, done");
    }
    for (float t = 0.0f; t < 1.3f; t += 0.003f) {
        const At a = at(t, 2, S, B);
        check(a.k >= 0.0f && a.k <= 1.0f && a.shell >= 0 && a.shell <= 1 && std::isfinite(a.k), "the sweep: k in 0..1, the shell 0 or 1");
    }

    // ---- the rounds asked
    check(slid_in(0.44f, 2, S, B) == 0 && slid_in(0.46f, 2, S, B) == 1 && slid_in(1.14f, 2, S, B) == 1 && slid_in(1.16f, 2, S, B) == 2 && slid_in(99.0f, 2, S, B) == 2, "two shells: one round at the end of each slide");
    check(slid_in(0.46f, 1, S, B) == 1 && slid_in(99.0f, 1, S, B) == 1, "one shell: never more than one round");
    {
        int was = 0;
        bool one_step = true;
        for (float t = 0.0f; t < 2.0f; t += 1.0f / 90.0f) { const int n = slid_in(t, 2, S, B); one_step = one_step && (n == was || n == was + 1); was = n; }
        check(one_step && was == 2, "at 90 pictures a second the count goes up one at a time, never down: one request a picture at most");
    }

    // ---- carrying on, and LG
    check(next_may_start(true, true, 5, 1, 4, 0), "the same gun, the last went in, shells and room: the next starts");
    check(!next_may_start(false, true, 5, 1, 4, 0), "another gun: it does not");
    check(!next_may_start(true, false, 5, 1, 4, 0), "the last did not go in: it does not");
    check(!next_may_start(true, true, 0, 1, 4, 0), "none carried any more: it does not");
    check(!next_may_start(true, true, 5, 4, 4, 0), "the gun is full: it does not");
    check(lg_ends_it(false, false), "LG let go before the port: the shells go back");
    check(!lg_ends_it(false, true), "LG held before the port: carry on");
    check(!lg_ends_it(true, false), "LG let go at the port or past it: BOTH STILL GO IN (the standing rule)");
    check(!lg_ends_it(true, true), "LG held at the port: carry on");

    // ---- the pump, played against the count (rack.cpp is not changed)
    { const int c[] = {0, 1, 2}; check(pump_raises(c, 3) == 1, "two shells into an empty gun: the pump comes due once, at the first"); }
    { const int c[] = {2, 3, 4}; check(pump_raises(c, 3) == 0, "two into a gun that was not empty: no pump from loading"); }
    { const int c[] = {0, 2}; check(pump_raises(c, 2) == 1, "both seen in one picture: still once"); }
    { const int c[] = {3, 2, 3, 4}; check(pump_raises(c, 4) == 0, "a pump due from a shot: loading raises no second one"); }

    std::printf("shellruletest: %d checks, %d failed\n", checks, fails);
    return fails ? 1 : 0;
}
