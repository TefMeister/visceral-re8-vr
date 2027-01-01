// scopelens.h -- rebuild 2 (2026-12-29, RE8-345 step 2): the rifle scope's camera keeps its own lens.
//
// This REFramework gives EVERY camera the headset's lens (VR::on_camera_get_projection_matrix), so a camera of our own that should see 20 degrees
// sees 102 and the scope has no zoom [verified-live 2026-12-29, v1.1.5 beside rebuild 2: fov 20.00, matrix 0.810 as the main camera's].
// REFramework has put its own jump at the start of the game's native function behind via.Camera.get_ProjectionMatrix. We put one of ours in front of
// it: ours calls theirs, then writes the scope camera's own lens over the answer, for that one camera (one pointer compare for every other).
// Which step runs last: ours, because it wraps theirs.
//
// Asleep until a camera named SCOPE_CAMERA exists: with no scope nothing is looked up twice a second but its name, and nothing is patched.
// It patches only when the function begins with the jump it expects (E9), else it says so and stands down. Switch: scopelens.
#pragma once
#include <cmath>
#include <string>

namespace vr8::scopelens {

void frame();               // UpdateBehavior, after gun::refresh()
std::string state_json();   // ,"scopelens":{...}

// a lens of `fov_deg` from top to bottom and `aspect` (width / height) written into a projection the headset's lens is in: `m` is 16 floats, column by
// column. The eye's sideways shift goes. 2027-01-01: the depth terms are the camera's OWN near and far cut when those are given (the headset's
// lens has the main camera's 1 cm cut: the scope camera, which asks for 0.6 m, saw the inside of its own tube [measured: both cameras' terms
// read -1.000003 / -0.010000]); with none given they stay. The game's form, read off the main camera: m[10] = far / (near - far),
// m[14] = near * far / (near - far), m[11] = -1.
inline bool own_lens(float* m, float fov_deg, float aspect, float near_m = 0.0f, float far_m = 0.0f) {
    if (!(fov_deg > 0.5f && fov_deg < 170.0f && aspect > 0.1f && aspect < 10.0f)) return false;
    const float y = 1.0f / std::tan(fov_deg * 3.14159265f / 360.0f);
    m[0] = y / aspect;
    m[5] = y;
    m[1] = m[4] = m[8] = m[9] = 0.0f;
    if (near_m > 0.001f && far_m > near_m * 2.0f && far_m < 1.0e6f) {
        m[10] = far_m / (near_m - far_m);
        m[14] = near_m * far_m / (near_m - far_m);
    }
    return true;
}

} // namespace vr8::scopelens
