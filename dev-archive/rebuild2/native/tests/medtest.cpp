// medtest.cpp -- the SHIPPED src/medrules.h (the med bottle in the hand, F-728) and src/pumpparts.h (the M1897's hammer and carrier, F-725),
// played through with no game. The carrier's and hammer's numbers are the recorded ones of 2026-12-29 (tools/sim/q_shotrec.lua).
#include "../src/medrules.h"
#include "../src/pumpparts.h"

#include <cstdio>

using namespace vr8;
using medrules::Act;
using medrules::Bottle;
using medrules::In;

static int g_checks = 0, g_bad = 0;
static void check(bool ok, const char* say) { ++g_checks; if (!ok) { ++g_bad; std::printf("FAILED: %s\n", say); } }

static In at(float now) { In i; i.in_play = true; i.shown = true; i.count = 3; i.now = now; return i; }

int main() {
    {   // asked, taken, the grip let go: it stays; RT drinks once; gone when the count has dropped
        Bottle b; In i = at(0.0f);
        check(b.step(i) == Act::NONE, "nothing asked, nothing done");
        i.ask = true; check(b.step(i) == Act::TAKE, "asked: taken"); b.took(0.0f); i.ask = false;
        for (int k = 1; k < 200; ++k) { i.now = k * 0.1f; check(b.step(i) == Act::NONE && b.held, "it stays in the hand with nothing pressed"); }
        i.now = 21.0f; i.rt = true; check(b.step(i) == Act::DRINK, "RT: drunk"); b.drinks(3, 21.0f);
        i.now = 21.1f; check(b.step(i) == Act::NONE, "RT kept down: not a second one");
        i.now = 21.4f; i.count = 2; check(b.step(i) == Act::NONE && b.held, "the count has dropped, the drink is not over");
        i.now = 22.3f; check(b.step(i) == Act::BACK && !b.held, "the drink is over: out of the hand");
        i.now = 22.4f; check(b.step(i) == Act::NONE, "and nothing more");
    }
    {   // RT down while it is taken is not a drink; refused (full health) it stays
        Bottle b; In i = at(0.0f); i.ask = true; i.rt = true; check(b.step(i) == Act::TAKE, "taken with RT down"); b.took(0.0f); i.ask = false;
        i.now = 0.1f; check(b.step(i) == Act::NONE, "RT was already down: no drink"); i.rt = false; i.now = 0.2f; b.step(i);
        i.rt = true; i.now = 0.3f; check(b.step(i) == Act::DRINK, "a fresh pull is one"); i.now = 0.4f;
        check(b.step(i) == Act::NONE && b.held, "refused by the caller: still in the hand"); i.rt = false; b.step(i); i.rt = true; check(b.step(i) == Act::DRINK, "and it can be tried again");
    }
    {   // asked again: back. A weapon drawn: forgotten, the hand left alone. The game took it: forgotten
        Bottle b; In i = at(10.0f); b.took(9.0f); i.ask = true; check(b.step(i) == Act::BACK && !b.held, "asked again: put back");
        b.took(10.0f); i.ask = false; i.weapon = true; i.now = 10.2f; check(b.step(i) == Act::NONE && b.held, "the gun reader is late: not yet");
        i.now = 10.6f; check(b.step(i) == Act::FORGET && !b.held, "a weapon in the hand: forgotten");
    }
    {   // the game empties the hand 0.15 s after the bottle was hung there: hung again, and it counts as held all the time; for ever gone: forgotten
        Bottle b; In i = at(11.0f); b.took(11.0f); i.now = 11.15f; i.shown = false; check(b.step(i) == Act::HANG && b.held, "gone: hung again");
        i.now = 11.17f; check(b.step(i) == Act::NONE, "not every frame"); i.now = 11.21f; check(b.step(i) == Act::HANG, "again a little later");
        i.shown = true; i.now = 11.3f; check(b.step(i) == Act::NONE && b.held && b.hung == 0, "it hangs: the count starts again");
        i.shown = false; int n = 0; Act a = Act::NONE; for (int k = 0; k < 400 && a != Act::FORGET; ++k) { i.now += 0.02f; a = b.step(i); n += a == Act::HANG; }
        check(a == Act::FORGET && !b.held && n == medrules::HANG_TRIES, "taken away every time: given up after the tries");
        b.took(20.0f); i.now = 20.1f; i.rt = false; b.step(i); i.rt = true; i.now = 20.2f; check(b.step(i) != Act::DRINK, "RT with no bottle in the hand drinks nothing");
    }
    {   // a menu or a cutscene: nothing is asked of the game; a drink nobody counts ends by the clock
        Bottle b; In i = at(5.0f); b.took(1.0f); i.in_play = false; i.weapon = true; i.ask = true; i.rt = true; check(b.step(i) == Act::NONE && b.held, "not in play: nothing");
        Bottle n; check(n.step(i) == Act::NONE, "not in play: not taken either");
        Bottle d; In j = at(1.0f); d.took(0.0f); d.drinks(-1, 1.0f); j.count = -1; j.now = 6.9f; check(d.step(j) == Act::NONE, "not known whether it was drunk: waited for"); j.now = 7.1f;
        check(d.step(j) == Act::BACK, "... but not for ever");
    }
    {   // the hammer: falls at the shot, stays down until the pump, cocked in its first sixth, stays cocked on the way home
        pumpparts::Hammer h; h.step(false, true, 0.0f); check(h.deg() < -85.9f, "a gun drawn: cocked");
        h.step(true, false, 0.0f); check(h.deg() == 0.0f, "a shot: down"); for (int k = 0; k < 100; ++k) h.step(true, false, 0.0f); check(h.deg() == 0.0f, "it stays down until the hand pumps");
        h.step(true, false, 0.136f); check(std::fabs(h.deg() + 68.8f) < 2.0f, "14 mm of 103: the recorded 69 degrees");
        h.step(true, false, 0.05f); check(std::fabs(h.deg() + 68.8f) < 2.0f, "back a little: it does not fall again");
        h.step(true, false, 0.36f); check(h.deg() < -85.9f, "37 mm: cocked"); h.step(false, false, 1.0f); h.step(false, false, 0.0f); check(h.deg() < -85.9f, "home again: still cocked");
        h.step(true, false, 0.0f); check(h.deg() == 0.0f, "the next shot: down again"); h.step(true, true, 0.0f); check(h.deg() == 0.0f, "drawn with its case still in: down");
    }
    {   // the carrier against the recording (way back): slide mm of 103 -> degrees
        const float rec[][2] = {{0, 0}, {14, 5.0f}, {37, 11.8f}, {58, 16.9f}, {79, 19.6f}, {95, 20.0f}, {103, 20.0f}};
        for (const auto& r : rec) check(std::fabs(pumpparts::carrier_deg(r[0] / 103.0f) - r[1]) < 1.0f, "the carrier follows the recorded turn within a degree");
    }
    std::printf("medtest: %d checks, %d failed\n", g_checks, g_bad);
    return g_bad == 0 ? 0 : 1;
}
