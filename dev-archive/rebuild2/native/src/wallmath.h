// wallmath.h -- rebuild 2 (2026-12-02, RE8-104): THE HAND WALL's sums. No game call in here: plain numbers in, plain
// numbers out, so tests/walltest.cpp runs the shipped sums with no game (tools/build.sh).
//
// THE SHAPES (design, 2026-12-02, Fable). Measured first (note 2026-12-01): the drawn hands move in the same frame as
// the controllers; the forearm is rigid, elbow to wrist 26.8 cm; the drawn wrists meet where the real controllers
// do (11.7 cm against 11.3 cm), so Ethan's hands already overlap when the controllers knock.
//   - a HAND is a ball: its middle HAND_FWD ahead of the wrist on the line elbow -> wrist (the palm), radius HAND_R.
//     No hand axis is needed for that, and it follows whatever the arm does.
//   - a FOREARM is a tube with round ends from the elbow to the wrist, radius ARM_R.
// THE WALL, hands only (step 1): three pairs can touch: hand against hand, the left hand against the right forearm,
// the right hand against the left forearm. Of the three the DEEPEST overlap is taken (never a sum: near a wrist the
// hand ball and the forearm tube of one arm overlap each other, and two pushes would count the same touch twice).
// Both hands are then moved apart along the line between the two shapes by exactly the overlap, shared by how fast
// each controller is moving: the one that moves gives way, the one held still stays (a hand you hold still is the
// wall the other one hits). Two still hands share it half and half; QUIET keeps that share from flickering.
// NOTHING IS REMEMBERED from frame to frame: the push is worked out fresh from where the controllers put the arms
// this frame, so it cannot drift, and it is gone the moment the hands part. No friction yet: the hands slide.
#pragma once
#include <cmath>

namespace vr8::wallmath {

struct V { float x, y, z; };
inline V operator+(V a, V b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline V operator-(V a, V b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline V operator*(V a, float k) { return {a.x * k, a.y * k, a.z * k}; }
inline float dot(V a, V b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline float len(V a) { return std::sqrt(dot(a, a)); }

struct Arm {
    V elbow, wrist;
    float speed;          // how fast its controller moves, metres a second (smoothed by the caller)
};
struct Sizes {
    float hand_r, arm_r, hand_fwd;   // metres
    bool hands_pair;                 // false = hand against hand is not counted (a gun is in the right hand)
};
enum Touch : int { NONE = 0, HAND_HAND = 1, LEFT_HAND_RIGHT_ARM = 2, RIGHT_HAND_LEFT_ARM = 3 };
struct Out {
    V push[2];            // [0] left, [1] right: how far each hand is moved (zero = not touched)
    float gap[3];         // surface to surface before the push, metres (negative = overlapping): hand-hand,
                          // left hand - right forearm, right hand - left forearm
    Touch touch;          // the pair that was pushed apart
};

constexpr float QUIET_MPS = 0.05f;   // a controller slower than about this counts as held still

// 2026-12-26 (F-691, RE8-338): THE WALL GIVES WAY BESIDE A GRIP ZONE. A pistol's magazine and slide zones sit within the reach
// of the right hand's ball and forearm tube, so the wall held the left palm 0.1 to 1.3 cm outside three of them and they never
// woke. How much of the push is kept, by how far the palm AS THE CONTROLLER HOLDS IT (before any push) is from the nearest zone's
// edge: all of it from YIELD_FAR_M out, none from YIELD_NEAR_M in (and inside the zone), a straight line between, so the drawn
// hand slides onto the real one over 3 cm of travel and never jumps. Nothing is remembered.
constexpr float YIELD_NEAR_M = 0.01f, YIELD_FAR_M = 0.04f;
inline float zone_yield(float gap_m) {
    if (!(gap_m > YIELD_NEAR_M)) return 0.0f;          // inside, at the edge, or not a number: no push
    if (gap_m >= YIELD_FAR_M) return 1.0f;
    return (gap_m - YIELD_NEAR_M) / (YIELD_FAR_M - YIELD_NEAR_M);
}

inline V hand_middle(const Arm& a, float fwd) {
    const V d = a.wrist - a.elbow;
    const float l = len(d);
    return l > 1e-4f ? a.wrist + d * (fwd / l) : a.wrist;
}
// the point of the tube's middle line (elbow..wrist) nearest to p
inline V nearest_on_arm(const Arm& a, V p) {
    const V d = a.wrist - a.elbow;
    const float l2 = dot(d, d);
    float t = l2 > 1e-8f ? dot(p - a.elbow, d) / l2 : 0.0f;
    t = t < 0.0f ? 0.0f : t > 1.0f ? 1.0f : t;
    return a.elbow + d * t;
}

// arms[0] = left, arms[1] = right
inline Out solve(const Arm arms[2], const Sizes& s) {
    Out out{};
    const V hl = hand_middle(arms[0], s.hand_fwd), hr = hand_middle(arms[1], s.hand_fwd);
    // each pair as (a point of the LEFT arm's shape, a point of the RIGHT arm's shape, the two radii added)
    const V left_pt[3] = {hl, hl, nearest_on_arm(arms[0], hr)};
    const V right_pt[3] = {hr, nearest_on_arm(arms[1], hl), hr};
    const float reach[3] = {s.hand_r + s.hand_r, s.hand_r + s.arm_r, s.hand_r + s.arm_r};
    int deepest = -1;
    for (int i = 0; i < 3; ++i) {
        out.gap[i] = len(left_pt[i] - right_pt[i]) - reach[i];
        if (i == 0 && !s.hands_pair) continue;
        if (out.gap[i] < 0.0f && (deepest < 0 || out.gap[i] < out.gap[deepest])) deepest = i;
    }
    if (deepest < 0) return out;
    V n = left_pt[deepest] - right_pt[deepest];          // from the right arm's shape toward the left arm's
    const float d = len(n);
    n = d > 1e-5f ? n * (1.0f / d) : V{0, 1, 0};         // dead centre: apart upward, a direction that never flips
    const float over = -out.gap[deepest];
    const float sl = arms[0].speed + QUIET_MPS, sr = arms[1].speed + QUIET_MPS;
    const float share_left = sl / (sl + sr);             // the mover gives way
    out.push[0] = n * (over * share_left);
    out.push[1] = n * (-over * (1.0f - share_left));
    out.touch = (Touch)(deepest + 1);
    return out;
}

} // namespace vr8::wallmath
