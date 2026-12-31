// spinetest.cpp -- the shipped src/spinemath.h (RE8-108: the stomach still, nothing above it moved), no game. A hip, two spine bones and a
// hand 60 cm further on, in ten thousand random stands: the hand must not move, whatever angle is taken out of the lower bone. The old way
// (the same angle put back into the upper bone) is worked out beside it: that is what carried the gun.
#include "../src/spinemath.h"
#include <cstdio>
#include <random>

namespace vr8 { Vec3 rotate(Quat q, Vec3 v) {      // base.cpp's, without its game
    const Vec3 t{2 * (q.y * v.z - q.z * v.y), 2 * (q.z * v.x - q.x * v.z), 2 * (q.x * v.y - q.y * v.x)};
    return {v.x + q.w * t.x + (q.y * t.z - q.z * t.y), v.y + q.w * t.y + (q.z * t.x - q.x * t.z), v.z + q.w * t.z + (q.x * t.y - q.y * t.x)};
} }
using namespace vr8;
using posemath::Pose;
static int n = 0, bad = 0;
static void is(bool ok, const char* what) { ++n; if (!ok) { ++bad; std::printf("FAIL %s\n", what); } }
static float mm(Vec3 a, Vec3 b) { return 1000.0f * std::sqrt((a.x - b.x) * (a.x - b.x) + (a.y - b.y) * (a.y - b.y) + (a.z - b.z) * (a.z - b.z)); }

int main() {
    std::mt19937 r(5); std::uniform_real_distribution<float> u(-1.0f, 1.0f);
    float worst = 0, worst_turn = 0, old_way = 0, belly = 0;
    for (int i = 0; i < 10000; ++i) {
        const Pose hip{{0, 0, 0}, posemath::qnorm({0.15f * u(r), u(r), 0.15f * u(r), 1.0f})};
        const Vec3 up0{0.01f * u(r), 0.10f, 0.02f * u(r)};
        const Quat q0 = posemath::axis_turn({1.0f, 0.4f * u(r), 0.4f * u(r)}, 15.0f * u(r));                       // the stride's tilt
        const Pose p1{{0.01f * u(r), 0.12f, 0.02f * u(r)}, posemath::axis_turn({1.0f, 0.4f * u(r), 0.4f * u(r)}, -22.0f * u(r))};
        const Pose hand{{0.2f, 0.25f, 0.45f}, posemath::axis_turn({u(r), u(r), 0.3f}, 90.0f * u(r))};
        const float a = 0.25f * u(r);                                                                                // up to 14 degrees
        const Pose base = posemath::mul(hip, Pose{up0, q0}), was = posemath::mul(posemath::mul(base, p1), hand);
        const auto s = spinemath::still(q0, p1, a);
        const Pose now = posemath::mul(posemath::mul(posemath::mul(hip, Pose{up0, s.lower}), s.upper), hand);
        worst = std::fmax(worst, mm(was.p, now.p));
        worst_turn = std::fmax(worst_turn, 1.0f - std::fabs(was.q.x * now.q.x + was.q.y * now.q.y + was.q.z * now.q.z + was.q.w * now.q.w));
        const Quat back{0, std::sin(a * 0.5f), 0, std::cos(a * 0.5f)};
        const Pose old = posemath::mul(posemath::mul(posemath::mul(hip, Pose{up0, s.lower}), Pose{p1.p, posemath::qmul(back, p1.q)}), hand);
        old_way = std::fmax(old_way, mm(was.p, old.p));
        const Vec3 front{0, 0, 0.12f};
        belly = std::fmax(belly, mm((base.p + rotate(base.q, front)), (base.p + rotate(posemath::mul(hip, Pose{up0, s.lower}).q, front))));
    }
    std::printf("  the hand moves at most %.4f mm (the old way: %.1f mm), the belly's front up to %.0f mm\n", worst, old_way, belly);
    is(worst < 0.01f && worst_turn < 1e-5f, "the hand stays where it was, place and turn");
    is(old_way > 5.0f, "and the old way did carry it (so this test can see it)");
    is(belly > 20.0f, "the stomach itself does turn");
    const Pose p1{{0, 0.12f, 0.01f}, {0, 0, 0, 1}};
    const auto none = spinemath::still({0, 0, 0, 1}, p1, 0.0f);
    is(mm(none.upper.p, p1.p) < 1e-4f && none.lower.w > 0.999999f, "no angle: nothing is changed");
    // the game's share, the fly camera all the way round, the bone's own small turn on top
    bool share = true;
    for (int deg = -179; deg <= 179; ++deg) {
        const float off = (float)deg * 3.14159265f / 180.0f, half = 0.5f * off;
        for (float own : {-6.0f, 0.0f, 6.0f})
            for (float flip : {0.0f, 180.0f}) {
                if (flip != 0.0f && std::abs(deg) < 170) continue;                 // only near straight behind may it stand the other way round
                const Quat lower = posemath::qmul(posemath::axis_turn({0, 1, 0}, (half * 180.0f / 3.14159265f) + flip), posemath::axis_turn({0, 1, 0}, own));
                const float left = spinemath::twist(posemath::qmul(posemath::axis_turn({0, 1, 0}, -spinemath::game_share(lower, off) * 180.0f / 3.14159265f), lower));
                share = share && std::fabs(left * 180.0f / 3.14159265f - own) < 0.05f;
            }
    }
    is(share, "the fly camera at any angle: what is left in the bone is its own turn");
    std::printf("spinetest: %d checks, %d failed\n", n, bad);
    return bad ? 1 : 0;
}
