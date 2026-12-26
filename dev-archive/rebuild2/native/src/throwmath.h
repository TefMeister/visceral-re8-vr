// throwmath.h -- rebuild 2 (2026-12-26, RE8-293): THE HAND'S SWING, FOR A MAGAZINE THROWN AWAY. No game in this file:
// native/tests/magthrowtest.cpp runs the shipped sums.
//
// Tefa (ideas, 2026-11-05): "throwing away a used mag, the ammo count should not change ... for show". A magazine let go of
// fell straight down (floormag.h: "NOT HERE: a throw's own speed"). Now it leaves the hand with the hand's own speed: where the
// left controller was in the game world is kept for the last few pictures, and the speed at the letting go is the way it went
// over about WINDOW_S, so one noisy picture does not decide it. The rounds are untouched: reload.cpp banks them as before.
#pragma once
#include <cmath>

namespace vr8::throwmath {

struct V { float x, y, z; };

constexpr int KEPT = 16;               // pictures remembered (0.18 s at 90 a second)
constexpr float WINDOW_S = 0.08f;      // the speed is taken over about this long
constexpr float JUMP_M = 0.5f;         // a hand that "moved" more than this in one picture jumped (tracking, a load): forgotten
constexpr float MAX_MPS = 8.0f;        // nobody throws a magazine faster; more is a reading gone wrong, cut to this
constexpr float STILL_MPS = 0.3f;      // slower than this is a magazine let go, not thrown: it falls straight

class Swing {
public:
    void forget() { n_ = 0; }
    // the hand's place in the game world this picture, and the clock
    void add(V p, float t) {
        if (!(std::isfinite(p.x) && std::isfinite(p.y) && std::isfinite(p.z) && std::isfinite(t))) { forget(); return; }
        if (n_ > 0) {
            const V& last = p_[(head_ + KEPT - 1) % KEPT];
            const float dx = p.x - last.x, dy = p.y - last.y, dz = p.z - last.z;
            if (std::sqrt(dx * dx + dy * dy + dz * dz) > JUMP_M || t <= t_[(head_ + KEPT - 1) % KEPT]) forget();
        }
        p_[head_] = p; t_[head_] = t;
        head_ = (head_ + 1) % KEPT;
        if (n_ < KEPT) ++n_;
    }
    // metres a second, now: from the newest picture back to the one nearest WINDOW_S before it
    V speed() const {
        if (n_ < 2) return {0, 0, 0};
        const int newest = (head_ + KEPT - 1) % KEPT;
        int from = newest;
        for (int k = 1; k < n_; ++k) {
            from = (head_ + KEPT - 1 - k) % KEPT;
            if (t_[newest] - t_[from] >= WINDOW_S) break;
        }
        const float dt = t_[newest] - t_[from];
        if (!(dt > 1e-4f)) return {0, 0, 0};
        V v{(p_[newest].x - p_[from].x) / dt, (p_[newest].y - p_[from].y) / dt, (p_[newest].z - p_[from].z) / dt};
        const float s = std::sqrt(v.x * v.x + v.y * v.y + v.z * v.z);
        if (s < STILL_MPS) return {0, 0, 0};
        if (s > MAX_MPS) { const float k = MAX_MPS / s; v = {v.x * k, v.y * k, v.z * k}; }
        return v;
    }
private:
    V p_[KEPT]{};
    float t_[KEPT]{};
    int head_ = 0, n_ = 0;
};

} // namespace vr8::throwmath
