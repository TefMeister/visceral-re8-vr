// holstertest.cpp -- the shipped rules of the holsters' second things (src/holstermath.h, src/thingslist.h), played through by hand. No game.
#include "../src/holstermath.h"
#include "../src/thingslist.h"

#include <cstdio>
#include <string>

using namespace vr8;
using holstermath::Does;
using holstermath::Means;
using holstermath::Press;
static int fails = 0, checks = 0;
static void check(bool ok, const char* what) { ++checks; if (!ok) { std::printf("FAIL %s\n", what); ++fails; } }

// one press at 100 frames a second: the grip goes down in `spot` at 1.00 s, and at `at` seconds into it something happens
struct Case { float let_go = 9, leave = 9, close = 9, sleep = 9; int to = -1; Means means = Means::TWO; };
struct Told { int mains = 0, seconds = 0; float at = -1; int spot = -1; };
static Told play(const Case& c, float until = 2.0f, int spot = 1) {
    Press p;
    Told out;
    p.step(false, spot, false, Means::TWO, 0.99f);
    for (int f = 0; f <= (int)(until * 100); ++f) {
        const float t = f * 0.01f;
        const int in = t >= c.leave ? c.to : t >= c.sleep ? -1 : spot;
        const Does d = p.step(t < c.let_go, in, t >= c.close || t >= c.sleep, c.means, 1.0f + t);
        if (d == Does::NOTHING) continue;
        (d == Does::MAIN ? out.mains : out.seconds)++;
        out.at = t; out.spot = p.spot;
    }
    return out;
}
static bool is(const Told& t, int mains, int seconds, float at) { return t.mains == mains && t.seconds == seconds && (mains + seconds == 0 || std::fabs(t.at - at) < 0.0151f); }

static uint32_t item_number(const std::string& name) {   // murmur3-32 over UTF-16, seed 0xFFFFFFFF: how the game numbers its items
    std::string b;
    for (char c : name) { b += c; b += '\0'; }
    uint32_t h = 0xFFFFFFFFu;
    auto mix = [](uint32_t k) { k *= 0xcc9e2d51u; k = (k << 15) | (k >> 17); return k * 0x1b873593u; };
    size_t i = 0;
    for (; i + 4 <= b.size(); i += 4) {
        uint32_t k = 0;
        for (int n = 0; n < 4; ++n) k |= (uint32_t)(uint8_t)b[i + n] << (8 * n);
        h ^= mix(k); h = (h << 13) | (h >> 19); h = h * 5 + 0xe6546b64u;
    }
    uint32_t k = 0;
    for (size_t n = i; n < b.size(); ++n) k |= (uint32_t)(uint8_t)b[n] << (8 * (n - i));
    if (i < b.size()) h ^= mix(k);
    h ^= (uint32_t)b.size(); h ^= h >> 16; h *= 0x85ebca6bu; h ^= h >> 13; h *= 0xc2b2ae35u; h ^= h >> 16;
    return h;
}

int main() {
    // a spot with two things
    check(is(play({.let_go = 0.10f}), 1, 0, 0.10f), "a short press: the main weapon, when the grip is let go");
    check(is(play({.let_go = 0.34f}), 1, 0, 0.34f), "let go just before the hold time: the main weapon");
    check(is(play({}), 0, 1, 0.35f), "held in the spot: the second thing, at the hold time, once");
    check(is(play({.let_go = 0.60f}), 0, 1, 0.35f), "letting go afterwards does nothing more");
    check(is(play({.leave = 0.20f}), 1, 0, 0.20f), "the hand pulled out with the grip down: the main weapon at once");
    check(is(play({.leave = 0.20f, .to = 3}), 1, 0, 0.20f), "pulled into a neighbour's spot: still the main weapon of the first");
    check(play({.leave = 0.20f, .to = 3}).spot == 1, "... of the spot it was pressed in");
    check(is(play({.leave = 0.50f}), 0, 1, 0.35f), "out only after the hold time: the second thing it is");
    check(is(play({.close = 0.20f}), 0, 0, 0), "a film or a screen in the middle of a press: nothing");
    check(is(play({.let_go = 0.30f, .close = 0.20f}), 0, 0, 0), "... and nothing when the grip is let go behind it");
    check(is(play({.sleep = 0.20f}), 0, 0, 0), "the controller falls asleep: that is not a hand pulled away");
    check(is(play({.close = 0.0f}), 0, 0, 0), "pressed behind a screen: nothing");
    // one meaning: at the press, no waiting, and a hold adds nothing
    check(is(play({.means = Means::ONLY_MAIN}), 1, 0, 0.0f), "one meaning, held long: the main weapon at the press, once");
    check(is(play({.let_go = 0.10f, .means = Means::ONLY_MAIN}), 1, 0, 0.0f), "one meaning, short: the same");
    check(is(play({.means = Means::ONLY_SECOND}), 0, 1, 0.0f), "the second thing in hand at its own spot: at the press, once, also after a hold");
    check(is(play({.leave = 0.20f, .means = Means::ONLY_SECOND}), 0, 1, 0.0f), "... and pulling away adds nothing");
    {   // a grip that was down before the hand came in is no press
        Press p;
        int any = 0;
        for (int f = 0; f < 200; ++f) any += p.step(true, f < 20 ? -1 : 1, false, Means::TWO, f * 0.01f) != Does::NOTHING;
        check(any == 0, "a grip carried into the spot does nothing");
        check(p.step(false, 1, false, Means::TWO, 2.1f) == Does::NOTHING, "... nor does letting it go there");
        check(p.begins(true, 1, false), "... the next press counts");
        p.step(true, 1, false, Means::TWO, 2.2f);
        check(!p.begins(true, 1, false), "a press begins once");
        check(p.step(false, 1, false, Means::TWO, 2.3f) == Does::MAIN, "... and is a press like any other");
    }
    {   // one long frame: down at 1.0, the next look at 1.6 finds the grip up
        Press p;
        p.step(true, 0, false, Means::TWO, 1.0f);
        check(p.step(false, 0, false, Means::TWO, 1.6f) == Does::MAIN, "a hitch over the hold time, let go meanwhile: the main weapon, never a bomb");
        check(std::fabs(p.held_s - 0.6f) < 1e-4f, "the time it was held is told");
    }
    {   // two presses after one another, in two spots
        Press p;
        p.step(true, 0, false, Means::TWO, 0.0f);
        check(p.step(false, 0, false, Means::TWO, 0.1f) == Does::MAIN && p.spot == 0, "the first press is its own spot's");
        p.step(true, 3, false, Means::TWO, 0.2f);
        check(p.waits && p.step(true, 3, false, Means::TWO, 0.56f) == Does::SECOND && p.spot == 3, "the second counts from its own beginning");
    }
    {   // a slow pull: still inside the spot, but on its way
        Press p;
        p.step(true, 1, false, Means::TWO, 0.0f);
        check(p.step(true, 1, false, Means::TWO, 0.2f, 0.09f) == Does::NOTHING && p.waits, "9 cm: a hand is never quite still, the press waits on");
        check(p.step(true, 1, false, Means::TWO, 0.3f, 0.11f) == Does::MAIN, "11 cm with RG down, still in the spot: a pull: the main weapon");
        check(p.step(true, 1, false, Means::TWO, 0.6f, 0.0f) == Does::NOTHING, "... and nothing more from that press");
    }
    // which spot has the hand
    {
        const float r[3] = {0.20f, 0.15f, 0.15f};
        const float a[3] = {0.18f, 0.10f, 0.40f}, b[3] = {0.25f, 0.30f, 0.40f}, gone[3] = {-1, -1, -1}, nan[3] = {std::nanf(""), 0.3f, 0.3f};
        check(holstermath::nearest(a, r, 3, -1, 1.4f) == 1, "in two at once: the nearer middle");
        check(holstermath::nearest(b, r, 3, 0, 1.4f) == 0, "25 cm from a 20 cm spot it was in: still in");
        check(holstermath::nearest(b, r, 3, -1, 1.4f) == -1, "... coming from outside: not in");
        check(holstermath::nearest(gone, r, 3, 0, 1.4f) == -1, "a hand that is not there is in none");
        check(holstermath::nearest(nan, r, 3, 0, 1.4f) == -1, "nor one with no place");
    }
    // RE8-270 b: what a press can mean
    {
        using holstermath::means_of;
        check(means_of(false, true, false, false, false) == Means::ONLY_MAIN && means_of(false, false, false, false, false) == Means::ONLY_MAIN, "no second thing: one meaning, no waiting");
        check(means_of(true, true, true, false, false) == Means::ONLY_MAIN, "the spot's gun in hand, no second thing in the case: a press puts it away at once");
        check(means_of(true, true, true, false, true) == Means::TWO, "the spot's gun in hand and its second thing in the case: short = away, long = the second thing (F-729)");
        check(is(play({.let_go = 0.10f, .means = means_of(true, true, true, false, true)}), 1, 0, 0.10f), "... a short press: the gun's word (away)");
        check(is(play({.means = means_of(true, true, true, false, true)}), 0, 1, holstermath::HOLD_S), "... held: the second thing");
        check(means_of(true, true, false, false, true) == Means::TWO, "another gun or nothing in hand: short = the gun, long = the second thing");
        check(means_of(true, true, false, true, true) == Means::TWO, "the second thing in hand: short swaps for the gun, long puts it away (Tefa 2026-12-25)");
        check(means_of(true, false, false, true, true) == Means::ONLY_SECOND, "... with no gun in the slot: any press puts it away");
        check(means_of(true, false, false, false, true) == Means::TWO, "no gun in the slot, hands empty: the long press still draws the second thing");
        // played through: the knife in hand at the right hip, a short press = the main weapon (the gun), a long one = the second (away)
        check(is(play({.let_go = 0.10f, .means = means_of(true, true, false, true, true)}), 1, 0, 0.10f), "knife in hand, short press: the spot's gun");
        check(is(play({.means = means_of(true, true, false, true, true)}), 0, 1, holstermath::HOLD_S), "knife in hand, held: put away");
    }
    // F-693: the head kept while the app flies
    {
        holstermath::HeldHead h;
        bool take = false;
        check(!h.step(false, true, true, 1, false, take) && !take, "no fly: the headset's own head");
        check(!h.step(true, false, true, 0, false, take) && !take && !h.held, "fly on while the game loads: nothing is kept yet");
        check(h.step(true, true, true, 1, false, take) && take, "fly on, in play: this head is kept");
        check(h.step(true, false, true, 1, false, take) && !take, "... and stays through a film");
        check(!h.step(true, false, true, 2, false, take) && !take && !h.held, "a load (a new player): let go");
        check(h.step(true, true, true, 2, false, take) && take, "... and taken again in play");
        check(!h.step(false, true, true, 2, false, take) && !h.held, "fly off: let go");
        check(!h.step(true, true, false, 2, false, take) && !h.held, "a head with no place is never kept");
        holstermath::HeldHead old;
        check(old.step(true, false, true, 0, true, take) && take, "the switch off: the first frame of fly, as before");
        check(old.step(true, false, true, 3, true, take) && !take, "... and it stays over a load, as before");
    }
    // the list of things: every number worked out again from its name
    for (const auto& c : things::COPIES) check(item_number(c.object) == c.id, c.object);
    int each[(int)things::Thing::COUNT] = {};
    for (const auto& c : things::COPIES) ++each[(int)c.thing];
    for (int i = 0; i < (int)things::Thing::COUNT; ++i) {
        const auto t = (things::Thing)i;
        things::Thing back = things::Thing::NONE;
        check(each[i] >= 2 && things::first_item(t) != 0 && things::of_item(things::first_item(t)) == t, "every thing has its copies");
        check(things::by_name(things::name(t), back) && back == t, "every thing is found by its word");
    }
    things::Thing t = things::Thing::MED;
    check(things::by_name("none", t) && t == things::Thing::NONE, "\"none\" is a word");
    check(!things::by_name("rocket", t), "a word that is none of them");
    const auto* mine = things::of_object("ri3051_Inventory");
    check(mine != nullptr && mine->thing == things::Thing::MINE && things::throwable(mine->thing), "a mine in the hand is a throwable");
    check(things::of_object("ri3022") != nullptr && !things::throwable(things::of_object("ri3022")->thing), "the knife is not");
    check(things::of_object("ri3012") == nullptr && things::of_object("") == nullptr, "a gun is none of these");
    std::printf("holstertest: %d checks, %d failed\n", checks, fails);
    return fails ? 1 : 0;
}
