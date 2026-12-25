// journaltest.cpp -- the shipped rules of the journal at the left back spot (src/journalstep.h), played through by hand. No game.
#include "../src/journalstep.h"

#include <cmath>
#include <cstdio>

using namespace vr8::journalstep;
static int fails = 0, checks = 0;
static void check(bool ok, const char* what) { ++checks; if (!ok) { std::printf("FAIL %s\n", what); ++fails; } }

static Asked fine() { Asked a; a.up = a.looking_at_item = a.at_a_gimmick = a.paused = a.restrained = 0; a.permitted = a.in_play = 1; return a; }

// the screen is up from `up_at` to `shut_at`, on the map; the page can be turned from `free_at`; a turn takes `takes` seconds (99 = it never works);
// the player turns to the files themselves at `self_at`
struct Case { float up_at = 0.1f, shut_at = 99, free_at = 0.4f, takes = 0.05f, self_at = 99; };
struct Told { int turns = 0, ends = 0; Does end = Does::NOTHING; float turn_at = -1, end_at = -1; };
static Told play(const Case& c, float until = 40.0f) {
    Turn t;
    Told out;
    t.start(10.0f);
    for (int f = 0; f <= (int)(until * 20); ++f) {
        const float now = f * 0.05f;
        const bool up = now >= c.up_at && now < c.shut_at;
        const bool files = up && (now >= c.self_at || (out.turns > 0 && now >= out.turn_at + c.takes));
        const Does d = t.step(up, up ? (files ? 0 : 1) : -1, up && now >= c.free_at, 10.0f + now);
        if (d == Does::NOTHING) continue;
        if (d == Does::TURN) { ++out.turns; out.turn_at = now; } else { ++out.ends; out.end = d; out.end_at = now; }
    }
    return out;
}
static bool near_to(float a, float b) { return std::fabs(a - b) < 0.051f; }

int main() {
    // the game's own refusals, one at a time
    check(may_open(fine()) == Answer::OPEN, "nothing against it: open");
    Asked a = fine(); a.up = 1; check(may_open(a) == Answer::UP_ALREADY, "up already");
    a = fine(); a.looking_at_item = 1; check(may_open(a) == Answer::ITEM_VIEW, "a thing looked at");
    a = fine(); a.at_a_gimmick = 1; check(may_open(a) == Answer::GIMMICK, "at a gimmick");
    a = fine(); a.paused = 1; check(may_open(a) == Answer::PAUSED, "paused");
    a = fine(); a.permitted = 0; check(may_open(a) == Answer::SEALED, "the story has it shut");
    a = fine(); a.in_play = 0; check(may_open(a) == Answer::NOT_IN_PLAY, "an event");
    a = fine(); a.restrained = 1; check(may_open(a) == Answer::RESTRAINED, "held shut");
    // anything that could not be asked goes to the button, even beside a refusal: the game then decides
    int Asked::*const each[] = {&Asked::up, &Asked::looking_at_item, &Asked::at_a_gimmick, &Asked::paused, &Asked::permitted, &Asked::in_play, &Asked::restrained};
    for (auto one : each) { a = fine(); a.*one = -1; check(may_open(a) == Answer::CANNOT_ASK, "one question unanswered"); a.paused = one == &Asked::paused ? -1 : 1; check(may_open(a) == Answer::CANNOT_ASK, "... beside a refusal"); }
    check(may_open(Asked{}) == Answer::CANNOT_ASK, "nothing could be asked");

    Told t = play({});
    check(t.turns == 1 && t.ends == 1 && t.end == Does::ON_FILES && near_to(t.turn_at, 0.4f) && t.end_at < 0.6f, "the plain case: one turn as soon as it can, then the files");
    t = play({.up_at = 99}); check(t.turns == 0 && t.ends == 1 && t.end == Does::NEVER_CAME && near_to(t.end_at, Turn::COME_S), "it never comes: said once, in time to let the pause go");
    t = play({.up_at = 1.9f, .free_at = 2.4f}); check(t.end == Does::ON_FILES, "a slow screen");
    t = play({.shut_at = 0.3f}); check(t.turns == 0 && t.ends == 1 && t.end == Does::CLOSED, "shut before it could be turned");
    t = play({.free_at = 25.0f}); check(t.turns == 1 && t.end == Does::ON_FILES && near_to(t.turn_at, 25.0f), "the game's first-time help over the map: the turn waits for it");
    t = play({.shut_at = 12.0f, .free_at = 99}); check(t.turns == 0 && t.end == Does::CLOSED, "help shut together with the screen");
    t = play({.takes = 99}); check(t.turns == 1 && t.ends == 1 && t.end == Does::WOULD_NOT_TURN && near_to(t.end_at, 0.4f + Turn::TURNED_S), "a turn that does not work is made once, never again");
    t = play({.shut_at = 0.5f, .takes = 99}); check(t.turns == 1 && t.end == Does::CLOSED, "shut during the turn");
    t = play({.free_at = 99, .self_at = 3.0f}); check(t.turns == 0 && t.end == Does::ON_FILES, "the player turned the page: left alone");
    Turn idle; check(idle.step(true, 1, true, 5.0f) == Does::NOTHING, "a screen the player opened with the button is never turned");
    t = play({}); check(t.ends == 1, "after the end nothing more is said");
    for (int i = 0; i <= (int)Answer::CANNOT_ASK; ++i) check(words((Answer)i)[0] != 0, "every answer has its words");
    std::printf("journaltest: %d checks, %d failed\n", checks, fails);
    return fails == 0 ? 0 : 1;
}
