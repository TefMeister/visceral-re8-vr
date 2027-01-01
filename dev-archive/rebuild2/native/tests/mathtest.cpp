// mathtest.cpp -- rebuild 2: the frame's own maths, checked against sums built another way (the SHIPPED base.cpp
// is compiled in, not a copy). Run by tools/build.sh --test. 2026-11-26.
#include "../src/base.h"
#include "../src/fingersway.h"
#include "../src/scopelens.h"

#include <cstdio>
#include <cstdlib>

using namespace vr8;

static int g_bad = 0;
static void near_eq(const char* what, Vec3 a, Vec3 b) {
    if (length(a - b) > 1e-4f) { ++g_bad; std::printf("FAIL %s: %f %f %f, wanted %f %f %f\n", what, a.x, a.y, a.z, b.x, b.y, b.z); }
}
// the same turn through the rotation matrix of a unit quaternion (the textbook form), not through rotate()'s sums
static Vec3 by_matrix(Quat q, Vec3 v) {
    const float xx = q.x * q.x, yy = q.y * q.y, zz = q.z * q.z, xy = q.x * q.y, xz = q.x * q.z, yz = q.y * q.z,
                wx = q.w * q.x, wy = q.w * q.y, wz = q.w * q.z;
    return {(1 - 2 * (yy + zz)) * v.x + 2 * (xy - wz) * v.y + 2 * (xz + wy) * v.z,
            2 * (xy + wz) * v.x + (1 - 2 * (xx + zz)) * v.y + 2 * (yz - wx) * v.z,
            2 * (xz - wy) * v.x + 2 * (yz + wx) * v.y + (1 - 2 * (xx + yy)) * v.z};
}

int main() {
    const float PI = 3.14159265f;
    // a quarter turn about up takes +X to -Z: the door leaf's rule ("the leaf at yaw t lies along (cos t, 0, -sin t)")
    const Quat quarter{0.0f, std::sin(PI / 4), 0.0f, std::cos(PI / 4)};
    near_eq("quarter turn of +X", rotate(quarter, {1, 0, 0}), {0, 0, -1});
    for (int deg = -170; deg <= 170; deg += 17) {
        const float t = deg * PI / 180.0f;
        near_eq("leaf at yaw t", rotate({0.0f, std::sin(t / 2), 0.0f, std::cos(t / 2)}, {1, 0, 0}), {std::cos(t), 0, -std::sin(t)});
    }
    std::srand(7);
    for (int i = 0; i < 200; ++i) {
        auto r = []() { return (float)std::rand() / RAND_MAX * 2.0f - 1.0f; };
        Quat q{r(), r(), r(), r()};
        const float n = std::sqrt(q.x * q.x + q.y * q.y + q.z * q.z + q.w * q.w);
        if (n < 0.1f) continue;
        q = {q.x / n, q.y / n, q.z / n, q.w / n};
        const Vec3 v{r() * 3, r() * 3, r() * 3};
        near_eq("rotate against the matrix", rotate(q, v), by_matrix(q, v));
        near_eq("there and back", rotate(conjugate(q), rotate(q, v)), v);
    }
    // 2026-12-29: a decimal result, handed back as a float or as a double (base.h decimal())
    for (int i = 0; i < 4000; ++i) {
        const float want = i < 8 ? 6.4f + i * 4.7683716e-7f : i < 16 ? (float)(i - 11) : ((float)std::rand() / RAND_MAX - 0.5f) * 400.0f;
        unsigned char as_double[8]{}, as_float[8]{};
        const double d = want;
        std::memcpy(as_double, &d, 8);
        std::memcpy(as_float, &want, 4);
        if (decimal(as_double, -99.0f) != want || decimal(as_float, -99.0f) != want) { if (g_bad++ < 5) std::printf("decimal: %.7f read as %.7f (double), %.7f (float)\n", want, decimal(as_double, -99.0f), decimal(as_float, -99.0f)); }
    }
    // 2026-12-29 (RE8-228): the empty hand's sway stays small, moves slowly, and never the two hands alike
    float widest = 0.0f, fastest = 0.0f, alike = 0.0f;
    for (int i = 0; i < 60000; ++i)
        for (int j = 0; j < 15; ++j) {
            const float t = i * 0.0139f, a = fingersway::deg(t, 0, j);
            widest = std::fmax(widest, std::fabs(a));
            fastest = std::fmax(fastest, std::fabs(fingersway::deg(t + 0.0139f, 0, j) - a));
            alike = std::fmax(alike, std::fabs(a - fingersway::deg(t, 1, j)));
        }
    if (!(widest <= fingersway::WIDEST_DEG && widest > 2.0f && fastest < 0.03f && alike > 1.0f)) { ++g_bad; std::printf("sway: widest %.2f deg, fastest %.3f deg a frame, apart %.2f\n", widest, fastest, alike); }
    // 2026-12-29 (RE8-345): the scope camera's lens over the headset's
    {
        float m[16] = {0.81f, 0, 0, 0, 0, 0.81f, 0, 0, 0.12f, -0.05f, 0.001f, -1.0f, 0, 0, 0.02f, 0};
        const bool ok = scopelens::own_lens(m, 20.0f, 2.0f);
        if (!ok || std::fabs(m[5] - 5.6713f) > 0.001f || std::fabs(m[0] - 2.8356f) > 0.001f || m[8] != 0.0f || m[9] != 0.0f || m[10] != 0.001f || m[11] != -1.0f || m[14] != 0.02f) { ++g_bad; std::printf("scope lens: wrong\n"); }
        // 2027-01-01: its own near and far cut: the main camera's own numbers give the main camera's own terms, the scope's give the scope's
        float d[16] = {0.81f, 0, 0, 0, 0, 0.81f, 0, 0, 0, 0, -1.000003f, -1.0f, 0, 0, -0.01f, 0};
        scopelens::own_lens(d, 102.0f, 1.0f, 0.01f, 4000.0f);
        if (std::fabs(d[10] + 1.0000025f) > 1e-6f || std::fabs(d[14] + 0.01f) > 1e-6f) { ++g_bad; std::printf("scope lens: the main camera's own cut does not give its own terms (%f %f)\n", d[10], d[14]); }
        scopelens::own_lens(d, 20.0f, 1.765f, 0.6f, 1000.0f);
        if (std::fabs(d[10] + 1.00060036f) > 1e-5f || std::fabs(d[14] + 0.60036f) > 1e-4f || d[11] != -1.0f) { ++g_bad; std::printf("scope lens: the near cut is wrong (%f %f)\n", d[10], d[14]); }
        float n[16] = {0.81f};
        if (scopelens::own_lens(n, 0.0f, 1.0f) || n[0] != 0.81f) { ++g_bad; std::printf("scope lens: a lens of nothing was written\n"); }
    }
    std::printf(g_bad == 0 ? "mathtest: all checks pass\n" : "mathtest: %d FAILED\n", g_bad);
    return g_bad == 0 ? 0 : 1;
}
