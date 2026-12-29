// medrules.h -- rebuild 2 (2026-12-29, F-728 / RE8-351): WHAT THE MED BOTTLE IN THE RIGHT HAND DOES NEXT. Plain rules, no game in them
// (native/tests/medtest.cpp plays them through).
//
// Tefa, wearing b323: "it should only work with RT press". So: asked for (RG in the right back spot, its card) it comes into the hand and
// stays there with the grip let go; asked again it goes back; RT drinks it; a weapon drawn, or the bottle gone from the hand by the game's
// own doing (a cutscene, a load), ends it without another call into the hand.
// The game finishes putting the old gun away about 0.15 s AFTER the bottle was hung in the hand, and empties the hand with it [measured
// 2026-12-29, frame by frame]: so a bottle found gone is hung there again, a few times, before it counts as taken away (praydog's gesture
// repeats its own for half a second for the same reason).
#pragma once

namespace vr8::medrules {

enum class Act { NONE, TAKE, BACK, DRINK, HANG, FORGET };   // HANG: into the hand again; FORGET: only the bottle itself is put to sleep, the hand is left as it is

constexpr float SETTLE_S = 0.5f;    // after it was taken: the gun reader and the game need this long to agree the hand holds no gun
constexpr float HANG_EVERY_S = 0.05f;
constexpr int HANG_TRIES = 20;      // in a row; a bottle seen in the hand starts the count again
constexpr float DRINK_MIN_S = 1.2f; // the bottle stays in the hand at least this long after RT
constexpr float DRINK_MAX_S = 6.0f; // ... and no longer than this, drunk or not

struct In {
    bool ask = false;               // asked for this frame
    bool rt = false;
    bool in_play = false;           // no menu, no cutscene, the hands are the player's
    bool weapon = false;            // a weapon is in the hand
    bool shown = false;             // what hangs in the hand is the bottle
    int count = -1;                 // meds in the case, -1 = not known
    float now = 0.0f;
};

struct Bottle {
    bool held = false, drinking = false, rt_was = true;
    float since = 0.0f;             // when it was taken; when RT was pulled
    int before = -1;                // meds in the case at that pull
    int hung = 0;                   // times it was hung again in a row
    float hung_at = 0.0f;

    void took(float now) { held = true; drinking = false; rt_was = true; since = hung_at = now; hung = 0; }
    void drinks(int count, float now) { drinking = true; before = count; since = now; }
    void gone() { held = drinking = false; }

    Act step(const In& in) {
        const bool pull = in.rt && !rt_was;
        rt_was = in.rt;
        if (!held) return in.ask && in.in_play ? Act::TAKE : Act::NONE;
        if (!in.in_play) return Act::NONE;               // decided when the player is back
        const float age = in.now - since;
        if (drinking) {
            const bool drunk = in.count >= 0 && before >= 0 && in.count < before;
            if ((drunk && age >= DRINK_MIN_S) || age >= DRINK_MAX_S) { gone(); return Act::BACK; }
            return Act::NONE;
        }
        if (age >= SETTLE_S && in.weapon) { gone(); return Act::FORGET; }
        if (in.ask) { gone(); return Act::BACK; }
        if (in.shown) { hung = 0; return pull ? Act::DRINK : Act::NONE; }
        if (hung >= HANG_TRIES) { gone(); return Act::FORGET; }
        if (in.now - hung_at < HANG_EVERY_S) return Act::NONE;
        ++hung;
        hung_at = in.now;
        return Act::HANG;
    }
};

} // namespace vr8::medrules
