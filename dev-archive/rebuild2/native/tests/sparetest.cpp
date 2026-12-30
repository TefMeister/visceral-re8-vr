// sparetest.cpp -- rebuild 2 (2026-12-30, RE8-273): which gun lives in the spare holster (src/sparerule.h), every case of Tefa's rule. No game.
#include "../src/sparerule.h"

#include <cstdio>

using namespace vr8::sparerule;

static int g_checks = 0, g_failed = 0;
static void check(bool ok, const char* say) { ++g_checks; if (!ok) { ++g_failed; std::printf("FAIL  %s\n", say); } }

int main() {
    const uint32_t LEMI = PISTOLS[0].item, M1911 = PISTOLS[1].item;
    const State gone{}, free_{true, false, false}, hand{true, true, false}, holster{true, false, true}, both{true, true, true};
    const auto p = [](State lemi, State m1911, uint32_t last, bool out = false) { return pick({lemi, m1911}, last, out); };

    // "which ever is not equipped or in the holsters"
    check(p(hand, free_, 0) == M1911, "the LEMI in the hand: the M1911 is the spare");
    check(p(free_, hand, 0) == LEMI, "the M1911 in the hand: the LEMI is the spare");
    check(p(holster, free_, LEMI) == M1911, "the LEMI holstered: the M1911, whatever was the spare last");
    check(p(free_, holster, M1911) == LEMI, "the M1911 holstered: the LEMI, whatever was the spare last");
    check(p(both, free_, LEMI) == M1911, "in the hand AND on its holster's slot (a drawn holster gun): the other");
    // "and when none is put in holsters, it's the last one that was in there"
    check(p(free_, free_, LEMI) == LEMI, "both free: the last spare, the LEMI");
    check(p(free_, free_, M1911) == M1911, "both free: the last spare, the M1911");
    check(p(free_, free_, 0) == LEMI, "both free and never a spare before: the first of the table");
    check(p(free_, free_, 12345u) == LEMI, "a file that names another gun counts as never");
    // "when the one in the spare holster gets sold, it automatically changes to the other"
    check(p(gone, free_, LEMI) == M1911, "the LEMI was the spare and is sold: the M1911");
    check(p(free_, gone, M1911) == LEMI, "the M1911 was the spare and is sold: the LEMI");
    // nothing left for it
    check(p(hand, gone, 0) == 0 && p(gone, holster, M1911) == 0, "one pistol, in the hand or a holster: empty");
    check(p(hand, holster, LEMI) == 0, "one in the hand, one holstered: empty");
    check(p(gone, gone, LEMI) == 0, "no pistol carried: empty");
    // out, in the left hand
    check(p(free_, free_, M1911, true) == M1911, "the spare is out: it stays the spare");
    check(p(free_, holster, M1911, true) == M1911, "the spare is out and its item is put on a holster's slot meanwhile: it stays until it is put away");
    check(p(free_, gone, M1911, true) == LEMI, "the spare is out and gone from the case (sold, a scene): the other");
    check(p(hand, gone, M1911, true) == 0, "... and with nothing free: empty");

    // the game's own hands
    {
        using C = vr8::sparerule::Scene;
        using S = C::Says;
        { C c; check(c.step(true, true, 1.0f) == S::NOTHING && c.step(true, false, 1.05f) == S::NOTHING, "a flicker hides nothing"); }
        { C c; c.step(true, true, 1.0f); check(c.step(true, true, 1.2f) == S::HIDE, "a scene hides it"); check(c.step(true, true, 1.3f) == S::NOTHING, "... once"); check(c.step(true, false, 5.0f) == S::SHOW, "after it: drawn"); check(c.step(true, false, 5.1f) == S::NOTHING, "... once"); }
        { C c; c.step(true, true, 1.0f); c.step(true, true, 1.2f); check(c.step(false, true, 1.3f) == S::NOTHING && c.step(false, false, 1.4f) == S::NOTHING, "gone in a scene: nothing is drawn"); }
    }
    // the left trigger (sparefire.h)
    {
        using T = vr8::sparerule::Trigger;
        using S = T::Says;
        { T t; check(t.step(true, true, 5, 1.0f, 0.27f) == S::SHOT, "a pull with rounds in it is a shot"); check(t.step(true, true, 4, 1.5f, 0.27f) == S::NOTHING, "held on: no second shot"); }
        { T t; check(t.step(true, true, 0, 1.0f, 0.27f) == S::EMPTY, "a pull on an empty gun clicks"); check(t.step(true, true, 0, 1.5f, 0.27f) == S::NOTHING, "... once"); }
        { T t; t.step(true, true, 5, 1.0f, 0.27f); t.step(false, true, 4, 1.1f, 0.27f); check(t.step(true, true, 4, 1.15f, 0.27f) == S::NOTHING, "a second pull too early waits"); check(t.step(true, true, 4, 1.28f, 0.27f) == S::SHOT, "... and goes off when the gun is ready"); }
        { T t; t.step(true, true, 5, 1.0f, 0.27f); t.step(false, true, 4, 1.1f, 0.27f); t.step(true, true, 4, 1.15f, 0.27f); t.step(false, true, 4, 1.2f, 0.27f); check(t.step(false, true, 4, 1.4f, 0.27f) == S::NOTHING, "a too early pull let go again is no shot"); }
        { T t; check(t.step(true, true, 3, 1.0f, 0.27f, true) == S::SHOT && t.step(true, true, 2, 1.2f, 0.27f, true) == S::NOTHING && t.step(true, true, 2, 1.28f, 0.27f, true) == S::SHOT, "a gun that fires on: held = the next shot at its own pace");
          check(t.step(true, true, 1, 1.6f, 0.27f, true) == S::SHOT, "... and the last"); check(t.step(true, true, 0, 2.0f, 0.27f, true) == S::NOTHING && t.step(true, true, 0, 3.0f, 0.27f, true) == S::NOTHING, "... empty while held: no click, no shot"); t.step(false, true, 0, 3.1f, 0.27f, true); check(t.step(true, true, 0, 3.2f, 0.27f, true) == S::EMPTY && t.step(true, true, 0, 4.0f, 0.27f, true) == S::NOTHING, "the next pull clicks once"); }
        { T t; t.step(true, true, 3, 1.0f, 0.27f, true); t.step(true, false, 2, 1.1f, 0.27f, true); check(t.step(true, true, 2, 2.0f, 0.27f, true) == S::NOTHING, "held through a menu: it does not fire on"); }
        { T t; check(t.step(true, false, 5, 1.0f, 0.27f) == S::NOTHING, "in a menu: no shot"); check(t.step(true, true, 5, 1.1f, 0.27f) == S::NOTHING, "a trigger held as the menu shuts is no shot"); t.step(false, true, 5, 1.2f, 0.27f); check(t.step(true, true, 5, 1.3f, 0.27f) == S::SHOT, "the next pull is"); }
    }
    std::printf("sparetest: %d checks, %d failed\n", g_checks, g_failed);
    return g_failed != 0;
}
