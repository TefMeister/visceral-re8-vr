// spreadmath.h -- rebuild 2 (2026-12-31, RE8-170): FINGERS GIVE WAY SIDEWAYS TOO. No game call in here: tests/spreadtest.cpp
// builds two hands out of plain numbers and lets them push each other with the shipped sums.
//
// Tefa, 2026-12-16 on b249: "i think fingers also need to separate, not just curl".
//
// Until now a finger had one number, its bend (fingermath.h); a touch from the side moved nothing. Here it gets a second one,
// its SPREAD: a turn at the knuckle alone, about the line square to both the bend and the bone, fed by the part of the way out that
// lies across the bend. The same rule as the bend's decides (bend_next: a share of what clears the overlap, then back when there is
// air), so a touch from the side spreads, one from above or below bends, one from between does some of each.
//
// THREE THINGS A REAL HAND DOES, kept here:
//   neighbours      a finger pushed against the one beside it takes that one along (keep_apart). Only NEW crowding counts: how near
//                   the pose itself has two fingers to each other is the pose's business. So the outer two bones are compared
//                   (knuckles always touch), and what the pose leaves free between them may be used up first.
//   a curled finger spreads less, a fist hardly at all: the limit goes down with how far the first bone points away from the palm's line
//   a held thing    a hand on a gun or a magazine keeps its fingers where they hold: no spread there (the caller says so)
// Plus is TOWARD THE LITTLE FINGER for the four fingers (the caller hands the line over turned that way), the thumb has no side.
#pragma once
#include "fingermath.h"

namespace vr8::spreadmath {
using namespace fingermath;

constexpr int FOUR = FINGERS - 1;                 // index, middle, ring, little: the ones that are neighbours
constexpr float CURL_KEEPS = 0.25f;               // what a finger bent square to the palm keeps of its limit
constexpr float NEAR_LEVER_M = 0.03f;             // two neighbours' nearest points are taken at least this far from the knuckle

// 0.35 of what clears it, at most 3 degrees a frame; back 0.25 of the spare air, at most 2 degrees; the point moves by its own lever
// (the knuckle alone turns: no 1.25); nearer than 1.5 cm to the knuckle, or 0.25 or less along the spread: not spread
constexpr BendRule RULE{0.35f, 3.0f, 2.0f, 0.25f, 2.0f, 1.0f, 0.015f, 0.25f};

inline float limit_of(float max_deg, float straight) {   // straight: the first bone against the palm's line, 1 = straight on, 0 = square to it
    const float k = straight > 1.0f ? 1.0f : straight < CURL_KEEPS ? CURL_KEEPS : straight;
    return max_deg * k;
}

// what the pose leaves free between finger p and p + 1, degrees: the gap between their outer two bones as drawn, plus what their
// spreads took of it (closing = s[p] - s[p+1]). free = 0 when the pose itself has them touching
struct Between { float free_deg = 90.0f; };
inline Between between(const Arm& me, int p, float closing_deg) {
    if (me.gone[p] || me.gone[p + 1]) return {};
    float best = 1e9f, lever = NEAR_LEVER_M;
    for (int a = 1; a < BONES; ++a)
        for (int b = 1; b < BONES; ++b) {
            V pa{}, pb{};
            const float g = gap(me.shape[p * BONES + a], me.shape[(p + 1) * BONES + b], pa, pb);
            if (g < best) { best = g; lever = std::fmax(NEAR_LEVER_M, len(pa - me.shape[p * BONES].a)); }
        }
    const float mm_per_deg = lever * 1000.0f * 3.14159265f / 180.0f;
    return {std::fmax(0.0f, best * 1000.0f / mm_per_deg + closing_deg)};
}

// no finger spread into its neighbour. What each finger wants is moved as little as it takes until none crowds the next one, and a finger
// that is touched counts for far more than one that is not: the free one gives way, two touched ones share. Written as t = s + the free room
// added up along the hand, "none crowds the next" is "t never falls", and the nearest such row is found exactly in one go (pool the
// neighbours that are the wrong way round into their weighted middle), so there is no going back and forth from frame to frame.
constexpr float TOUCHED_WEIGHS = 1000.0f;
inline void keep_apart(float s[FOUR], const Between free[FOUR - 1], const bool touched[FOUR], const float limit[FOUR]) {
    float room[FOUR] = {0.0f}, mean[FOUR], weight[FOUR];
    int size[FOUR], pools = 0;
    for (int f = 0; f + 1 < FOUR; ++f) room[f + 1] = room[f] + free[f].free_deg;
    for (int f = 0; f < FOUR; ++f) {
        mean[pools] = s[f] + room[f];
        weight[pools] = touched[f] ? TOUCHED_WEIGHS : 1.0f;
        size[pools++] = 1;
        while (pools > 1 && mean[pools - 2] > mean[pools - 1]) {
            const float w = weight[pools - 2] + weight[pools - 1];
            mean[pools - 2] = (mean[pools - 2] * weight[pools - 2] + mean[pools - 1] * weight[pools - 1]) / w;
            weight[pools - 2] = w;
            size[pools - 2] += size[pools - 1];
            --pools;
        }
    }
    for (int q = 0, f = 0; q < pools; ++q) for (int i = 0; i < size[q]; ++i, ++f) if (size[q] > 1) s[f] = mean[q] - room[f];
    // each one's limit, and what the limits of its neighbours leave it (a finger that can go no further stops the one behind it)
    float up = limit[FOUR - 1], low = -limit[0];
    for (int f = FOUR - 1; f >= 0; --f) { up = f == FOUR - 1 ? limit[f] : std::fmin(limit[f], up + free[f].free_deg); s[f] = std::fmin(s[f], up); }
    for (int f = 0; f < FOUR; ++f) { low = f == 0 ? -limit[f] : std::fmax(-limit[f], low - free[f - 1].free_deg); s[f] = std::fmax(s[f], low); }
}

struct Side { Knuckle line[FINGERS]; float straight[FINGERS]; };   // each finger's knuckle and its spread line, in the world; how straight it is

// one hand's spreads
struct Hand {
    float s[FINGERS]{};                 // degrees, drawn next frame
    float along[FINGERS]{};             // the way out along the spread, for the trace and the tests
    float gap_mm[FINGERS]{};            // to the other arm's own shapes

    bool any() const { for (float v : s) if (v != 0.0f) return true; return false; }
    // nothing to meet, or the hand holds something: every finger runs back
    void rest() { for (int f = 0; f < FINGERS; ++f) { along[f] = 0.0f; gap_mm[f] = 999.0f; s[f] += s[f] > 0.0f ? -std::fmin(RULE.back_max, s[f]) : std::fmin(RULE.back_max, -s[f]); } }

    // the next frame's numbers, from both arms as drawn now
    void step(const Arm& me, const Arm& other, const Side& side, float max_deg, float thumb_max_deg) {
        const Gaps g = measure(me, other);
        float limit[FINGERS];
        bool touched[FINGERS];
        Between free[FOUR - 1];
        for (int p = 0; p < FOUR - 1; ++p) free[p] = between(me, p, s[p] - s[p + 1]);
        for (int f = 0; f < FINGERS; ++f) {
            limit[f] = limit_of(f == FINGERS - 1 ? thumb_max_deg : max_deg, side.straight[f]);
            gap_mm[f] = g.with[f] < 0 ? 999.0f : g.gap[f] * 1000.0f;
            touched[f] = gap_mm[f] < 0.0f;
            along[f] = 0.0f;
            float lever = 0.0f;
            if (g.with[f] >= 0) {
                if (touched[f]) { const Turn t = turn_of(me, other, f, side.line[f], RULE.lever_min_m); along[f] = t.along; lever = t.lever_m; }
                else lever = len(cross(side.line[f].axis, g.at[f] - side.line[f].at));
            }
            BendRule r = RULE;
            r.air_mm = g.air[f] * 1000.0f;
            s[f] = bend_next(s[f], gap_mm[f], lever, along[f], limit[f], r);
        }
        keep_apart(s, free, touched, limit);
    }
};

} // namespace vr8::spreadmath
