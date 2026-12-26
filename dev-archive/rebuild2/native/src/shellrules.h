// shellrules.h -- rebuild 2 (2026-12-26, RE8-296 with RE8-292's shell part): HOW MANY SHELLS A POUCH GRAB TAKES, AND WHEN EACH
// GOES IN. No game in this file: native/tests/shellruletest.cpp runs the shipped rule. shells.cpp feeds it and does what it says.
//
// Tefa, 2026-12-26: "no LT presses, automatically loads 2 shells with hand animated to push in the shells". One pouch grab takes
// TWO shells (one if only one is carried, or the gun has room for only one). At the port both go in one after the other by
// themselves: once ammo is in the loading zone the loading finishes, whether or not the left grip is still held.
// The plan: engine-research (the reader's note of 2026-12-26, RE8-296).
#pragma once

namespace vr8::shellrules {

constexpr int PER_GRAB = 2;

// how many shells one pouch grab takes. carried / loaded / cap as ammo.h gives them (-1 = not known);
// pending = rounds already asked of the game and not yet answered. Not known = the careful answer, one.
inline int grab_count(int carried, int loaded, int cap, int pending) {
    if (carried == 0) return 0;
    const int have = carried < 0 ? 1 : carried - pending;
    const int room = (cap <= 0 || loaded < 0) ? 1 : cap - loaded - pending;
    int n = PER_GRAB;
    if (have < n) n = have;
    if (room < n) n = room;
    return n < 0 ? 0 : n;
}

enum class Phase { SLIDE, BETWEEN, DONE };
struct At { Phase phase; int shell; float k; };   // shell: 0 the first, 1 the second; k: 0..1 through the phase

// where the sequence is, t seconds after the first shell reached the port, n shells in the hand
inline At at(float t, int n, float slide_s, float between_s) {
    if (n <= 0 || t < 0.0f || !(slide_s > 0.0f)) return {Phase::DONE, 0, 1.0f};
    const float between = between_s > 0.0f ? between_s : 0.0f, period = slide_s + between;
    int i = (int)(t / period);
    if (i >= n) return {Phase::DONE, n - 1, 1.0f};
    const float r = t - (float)i * period;
    if (r < slide_s) return {Phase::SLIDE, i, r / slide_s};
    if (i == n - 1) return {Phase::DONE, i, 1.0f};
    return {Phase::BETWEEN, i, (r - slide_s) / between};   // between > 0 here: with none, r < slide_s always held
}

// how many shells' slides have ended by t: the frame step asks the game for one round each time this goes up
inline int slid_in(float t, int n, float slide_s, float between_s) {
    int done = 0;
    const float period = slide_s + (between_s > 0.0f ? between_s : 0.0f);
    for (int i = 0; i < n; ++i) if (t >= (float)i * period + slide_s) ++done;
    return done;
}

// may the NEXT shell start its slide? (asked once, as its slide would begin)
inline bool next_may_start(bool same_gun, bool last_went_in, int carried, int loaded, int cap, int pending) {
    return same_gun && last_went_in && grab_count(carried, loaded, cap, pending) >= 1;
}

// does letting LG go end it? only before the port; from the port on the loading finishes by itself
inline bool lg_ends_it(bool at_port_or_past, bool lg_held) { return !at_port_or_past && !lg_held; }

} // namespace vr8::shellrules
