// pulltest.cpp -- the shipped src/pullmath.h (when a pulled trigger counts as pressed) and src/xrmini.h (the headset library's shapes), no game
// (2026-12-31, RE8-210). With openxr.h found by CMake (PULLTEST_OPENXR) every size, place and number is held against the real header.
#include "../src/pullmath.h"
#include "../src/xrmini.h"
#include <cmath>
#include <cstddef>
#include <cstdio>
#include <limits>
#ifdef PULLTEST_OPENXR
#include <openxr/openxr.h>
#endif

static int g_n = 0, g_bad = 0;
static void is(bool ok, const char* what) { ++g_n; if (!ok) { ++g_bad; std::printf("FAIL %s\n", what); } }

int main() {
    using namespace vr8::pullmath;
    is(clean(0.0f) == 0.0f && clean(0.009f) == 0.0f, "rest is no pull");
    is(clean(0.02f) == 0.02f, "the first touch counts: no dead zone");
    is(clean(1.2f) == 1.0f && clean(-0.3f) == 0.0f, "never outside 0..1");
    is(clean(std::numeric_limits<float>::quiet_NaN()) == 0.0f, "not a number is no pull");
    is(!pressed(0.49f, false) && pressed(0.50f, false), "fires half way");
    is(pressed(0.45f, true) && !pressed(0.39f, true), "lets go a little further out");
    // a slow pull all the way in and out: pressed once, let go once
    int downs = 0, ups = 0; bool was = false; float down_at = -1, up_at = -1;
    for (int i = 0; i <= 200; ++i) {
        const float p = i <= 100 ? i / 100.0f : (200 - i) / 100.0f;
        const bool now = pressed(p, was);
        if (now && !was) { ++downs; down_at = p; }
        if (!now && was) { ++ups; up_at = p; }
        was = now;
    }
    is(downs == 1 && ups == 1 && std::fabs(down_at - 0.5f) < 0.011f && up_at < 0.41f && up_at > 0.38f, "one slow pull = one press");
    // a finger trembling at half way: one press, no stutter
    downs = 0; was = false;
    for (int i = 0; i < 400; ++i) { const bool now = pressed(0.5f + 0.04f * std::sin(i * 0.7f), was); downs += now && !was; was = now; }
    is(downs == 1, "a trembling finger fires once");
    is(!pressed(0.55f, true, 0.6f, 0.9f), "a let-go point above the firing point counts as the firing point");
    is(sane(0.7f, 0.5f) == 0.7f && sane(0.0f, 0.5f) == 0.5f && sane(3.0f, 0.5f) == 0.5f && sane(std::numeric_limits<float>::quiet_NaN(), 0.5f) == 0.5f, "a silly number in the file is not taken");
#ifdef PULLTEST_OPENXR
    using namespace vr8;
    is(sizeof(xr::ActionCreateInfo) == sizeof(XrActionCreateInfo) && offsetof(xr::ActionCreateInfo, name) == offsetof(XrActionCreateInfo, actionName) &&
       offsetof(xr::ActionCreateInfo, kind) == offsetof(XrActionCreateInfo, actionType) && offsetof(xr::ActionCreateInfo, hands) == offsetof(XrActionCreateInfo, countSubactionPaths) &&
       offsetof(xr::ActionCreateInfo, hand_paths) == offsetof(XrActionCreateInfo, subactionPaths) && offsetof(xr::ActionCreateInfo, shown_name) == offsetof(XrActionCreateInfo, localizedActionName), "ActionCreateInfo");
    is(sizeof(xr::Binding) == sizeof(XrActionSuggestedBinding) && offsetof(xr::Binding, path) == offsetof(XrActionSuggestedBinding, binding), "Binding");
    is(sizeof(xr::SuggestedBindings) == sizeof(XrInteractionProfileSuggestedBinding) && offsetof(xr::SuggestedBindings, profile) == offsetof(XrInteractionProfileSuggestedBinding, interactionProfile) &&
       offsetof(xr::SuggestedBindings, count) == offsetof(XrInteractionProfileSuggestedBinding, countSuggestedBindings) && offsetof(xr::SuggestedBindings, bindings) == offsetof(XrInteractionProfileSuggestedBinding, suggestedBindings), "SuggestedBindings");
    is(sizeof(xr::StateGetInfo) == sizeof(XrActionStateGetInfo) && offsetof(xr::StateGetInfo, action) == offsetof(XrActionStateGetInfo, action) && offsetof(xr::StateGetInfo, hand) == offsetof(XrActionStateGetInfo, subactionPath), "StateGetInfo");
    is(sizeof(xr::StateBool) == sizeof(XrActionStateBoolean) && offsetof(xr::StateBool, now) == offsetof(XrActionStateBoolean, currentState) && offsetof(xr::StateBool, active) == offsetof(XrActionStateBoolean, isActive), "StateBool");
    is(sizeof(xr::StateFloat) == sizeof(XrActionStateFloat) && offsetof(xr::StateFloat, now) == offsetof(XrActionStateFloat, currentState) && offsetof(xr::StateFloat, active) == offsetof(XrActionStateFloat, isActive), "StateFloat");
    is(xr::TYPE_STATE_BOOL == XR_TYPE_ACTION_STATE_BOOLEAN && xr::TYPE_STATE_FLOAT == XR_TYPE_ACTION_STATE_FLOAT && xr::TYPE_ACTION_CREATE == XR_TYPE_ACTION_CREATE_INFO &&
       xr::TYPE_SUGGESTED == XR_TYPE_INTERACTION_PROFILE_SUGGESTED_BINDING && xr::TYPE_STATE_GET == XR_TYPE_ACTION_STATE_GET_INFO && xr::INPUT_BOOL == XR_ACTION_TYPE_BOOLEAN_INPUT && xr::INPUT_FLOAT == XR_ACTION_TYPE_FLOAT_INPUT, "the numbers");
    const char* with = "with the real openxr.h";
#else
    const char* with = "openxr.h not on this PC: its shapes were not compared";
#endif
    std::printf("pulltest: %d checks, %d failed (%s)\n", g_n, g_bad, with);
    return g_bad == 0 ? 0 : 1;
}
