// magthrowtest.cpp -- the hand's swing for a thrown magazine (src/throwmath.h, RE8-293). No game. Expected values written out by hand.
#include "../src/throwmath.h"
#include <cstdio>

using namespace vr8::throwmath;
static int fails = 0, checks = 0;
static void check(bool ok, const char* what) { ++checks; if (!ok) { std::printf("FAIL %s\n", what); ++fails; } }
static bool near(float a, float b, float eps = 0.02f) { return std::fabs(a - b) < eps; }

int main() {
    const float dt = 1.0f / 90.0f;
    {   // a hand moving at 2 m/s to the right and 1 m/s up, for a quarter second
        Swing s;
        for (int i = 0; i < 23; ++i) s.add({2.0f * i * dt, 1.0f + 1.0f * i * dt, 3.0f}, 10.0f + i * dt);
        const V v = s.speed();
        check(near(v.x, 2.0f) && near(v.y, 1.0f) && near(v.z, 0.0f), "a steady swing: its own speed, 2 right and 1 up");
    }
    {   // a still hand, with a millimetre of tracking noise
        Swing s;
        for (int i = 0; i < 30; ++i) s.add({(i % 2) * 0.001f, 1.0f, 0.0f}, i * dt);
        const V v = s.speed();
        check(v.x == 0.0f && v.y == 0.0f && v.z == 0.0f, "a still hand: let go, not thrown: no speed at all");
    }
    {   // one or no picture
        Swing s;
        check(s.speed().x == 0.0f, "nothing remembered: no speed");
        s.add({1, 1, 1}, 0.0f);
        check(s.speed().x == 0.0f && s.speed().y == 0.0f, "one picture: no speed");
    }
    {   // a jump of the tracking (a metre in one picture) is not a throw
        Swing s;
        for (int i = 0; i < 10; ++i) s.add({0.0f, 1.0f, 0.0f}, i * dt);
        s.add({1.0f, 1.0f, 0.0f}, 10 * dt);
        const V v = s.speed();
        check(v.x == 0.0f, "a jump of a metre in one picture: forgotten, no 90 m/s throw");
        for (int i = 11; i < 20; ++i) s.add({1.0f + 1.5f * (i - 10) * dt, 1.0f, 0.0f}, i * dt);
        check(near(s.speed().x, 1.5f), "... and after it the speed is the new movement's own");
    }
    {   // faster than anyone throws: cut to the most, the direction kept
        Swing s;
        for (int i = 0; i < 20; ++i) s.add({0.2f * i, 1.0f + 0.2f * i, 0.0f}, i * dt);   // 18 m/s each way, under the jump limit per picture
        const V v = s.speed();
        const float sp = std::sqrt(v.x * v.x + v.y * v.y + v.z * v.z);
        check(near(sp, MAX_MPS, 0.01f) && near(v.x, v.y), "a reading far too fast: cut to 8 m/s, the direction kept");
    }
    {   // the hand stops just before letting go: the speed is the last 0.08 s, not the swing before
        Swing s;
        int i = 0;
        for (; i < 15; ++i) s.add({3.0f * i * dt, 1.0f, 0.0f}, i * dt);
        const float x = 3.0f * 14 * dt;
        for (; i < 30; ++i) s.add({x, 1.0f, 0.0f}, i * dt);
        check(s.speed().x == 0.0f, "swung, then held still for a sixth of a second: it falls straight");
    }
    {   // not-a-number and a clock that goes back: forgotten, never a wild number
        Swing s;
        for (int i = 0; i < 10; ++i) s.add({1.0f * i * dt, 1.0f, 0.0f}, i * dt);
        s.add({std::nanf(""), 1.0f, 0.0f}, 10 * dt);
        check(s.speed().x == 0.0f, "a place that is not a number: forgotten");
        for (int i = 0; i < 10; ++i) s.add({1.0f * i * dt, 1.0f, 0.0f}, 5.0f + i * dt);
        s.add({0.2f, 1.0f, 0.0f}, 1.0f);
        check(s.speed().x == 0.0f, "a clock that went back: forgotten");
    }
    {   // where it lands: thrown level at 3 m/s from 1.2 m up, it is 1.48 m away when it reaches the floor (t = sqrt(2 * 1.2 / 9.8) = 0.495 s)
        const float t = std::sqrt(2.0f * 1.2f / 9.8f);
        check(near(t, 0.495f, 0.002f) && near(3.0f * t, 1.48f, 0.01f) && t < 1.6f, "a level throw lands 1.5 m away, well inside the time a falling magazine is drawn");
        // thrown up at 3 m/s from 1.2 m: up for 0.31 s, down in 1.2 + 0.46 m: 0.31 + 0.58 = 0.89 s, still inside 1.6 s
        const float up = 3.0f / 9.8f, top = 1.2f + 3.0f * 3.0f / (2.0f * 9.8f);
        check(up + std::sqrt(2.0f * top / 9.8f) < 1.6f, "thrown upward at 3 m/s it still lands inside the time");
    }
    std::printf("magthrowtest: %d checks, %d failed\n", checks, fails);
    return fails ? 1 : 0;
}
