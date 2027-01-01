// scopelens.cpp -- see scopelens.h. REFramework's side of it was read in praydog's source (credit praydog).
#include "scopelens.h"

#include "base.h"
#include "gun.h"
#include "switches.h"

#include <windows.h>

#include <atomic>
#include <cstdint>
#include <cstdio>
#include <cstring>

namespace vr8::scopelens {

namespace {
const wchar_t* const SCOPE_CAMERA = L"ScopeCam2";   // the scope's own camera (re-village-scope-vr v1.1.5's name, kept)
constexpr const char* RIFLE = "ri3042_Inventory";
constexpr float LOOK_EVERY_S = 0.5f;
constexpr int WRAPPER_BYTES = 1000;                 // REFramework's own search length
constexpr intptr_t NEAR_BYTES = 0x70000000;         // a jump of 5 bytes reaches this far

using Lens = float* (*)(void* camera, float* out);
std::atomic<Lens> g_next{nullptr};                  // REFramework's jump target
std::atomic<void*> g_camera{nullptr};               // the scope's camera, nullptr = none: compared, never read, on the render threads
std::atomic<float> g_fov{0.0f}, g_aspect{0.0f}, g_near{0.0f}, g_far{0.0f};
std::atomic<unsigned> g_answers{0};
float g_look_at = -10.0f;
enum class Patch { NONE, PUT, REFUSED } g_patch = Patch::NONE;

float* ours(void* camera, float* out) {
    float* const r = g_next.load(std::memory_order_acquire)(camera, out);
    if (camera != nullptr && camera == g_camera.load(std::memory_order_relaxed) && out != nullptr &&
        own_lens(out, g_fov.load(std::memory_order_relaxed), g_aspect.load(std::memory_order_relaxed), g_near.load(std::memory_order_relaxed),
                 g_far.load(std::memory_order_relaxed)))
        g_answers.fetch_add(1, std::memory_order_relaxed);
    return r;
}

// the native function behind the wrapper, found the way REFramework finds it
uint8_t* native_function() {
    auto* m = API::get()->tdb()->find_method("via.Camera", "get_ProjectionMatrix");
    auto* f = m != nullptr ? (uint8_t*)m->get_function_raw() : nullptr;
    if (f == nullptr) return nullptr;
    const uint8_t pattern[3][4] = {{0x49, 0x8B, 0xC8, 0xE8}, {0x48, 0x8B, 0xCB, 0xE8}, {0x48, 0x89, 0xF2, 0xE8}};
    for (const auto& p : pattern)
        for (int i = 0; i < WRAPPER_BYTES; ++i)
            if (std::memcmp(f + i, p, 4) == 0) { int32_t rel = 0; std::memcpy(&rel, f + i + 4, 4); return f + i + 8 + rel; }
    return nullptr;
}

// a few bytes within a short jump's reach of `at`
uint8_t* near_page(uint8_t* at) {
    SYSTEM_INFO si{};
    GetSystemInfo(&si);
    const intptr_t step = (intptr_t)si.dwAllocationGranularity, base = (intptr_t)at & ~(step - 1);
    for (intptr_t d = step; d < NEAR_BYTES; d += step)
        for (const intptr_t a : {base - d, base + d})
            if (a > 0x10000) if (void* p = VirtualAlloc((void*)a, 64, MEM_RESERVE | MEM_COMMIT, PAGE_READWRITE); p != nullptr) return (uint8_t*)p;
    return nullptr;
}

const char* put_in() {
    uint8_t* const f = native_function();
    if (f == nullptr) return "the native lens function was not found";
    if (((uintptr_t)f & 7) != 0) return "the lens function does not start on an 8-byte line";
    if (f[0] != 0xE9) return "the lens function does not begin with REFramework's jump";
    int32_t rel = 0;
    std::memcpy(&rel, f + 1, 4);
    g_next.store((Lens)(f + 5 + rel), std::memory_order_release);
    uint8_t* const relay = near_page(f);
    if (relay == nullptr) return "no memory near the lens function";
    const uint8_t jump[6] = {0xFF, 0x25, 0, 0, 0, 0};   // jmp [the eight bytes after this]
    const Lens to = &ours;
    std::memcpy(relay, jump, 6);
    std::memcpy(relay + 6, &to, 8);
    DWORD old = 0;
    if (!VirtualProtect(relay, 64, PAGE_EXECUTE_READ, &old)) return "the relay could not be made runnable";
    FlushInstructionCache(GetCurrentProcess(), relay, 64);
    int64_t now = 0, then = 0;
    std::memcpy(&now, f, 8);
    then = now;
    const int32_t rel_ours = (int32_t)(relay - (f + 5));
    std::memcpy((uint8_t*)&then + 1, &rel_ours, 4);
    if (!VirtualProtect(f, 8, PAGE_EXECUTE_READWRITE, &old)) return "the lens function could not be opened for writing";
    const bool same = InterlockedCompareExchange64((volatile LONG64*)f, then, now) == now;   // all eight bytes at once: no thread sees half a jump
    DWORD back = 0;
    VirtualProtect(f, 8, old, &back);
    FlushInstructionCache(GetCurrentProcess(), f, 8);
    return same ? nullptr : "the lens function changed under us";
}

MO* find_camera() {
    static Call current("via.SceneManager", "get_CurrentScene", 0);
    static Call find("via.Scene", "findGameObject(System.String)", 1);
    MO* go = find.ptr(current.ptr(API::get()->get_native_singleton("via.SceneManager")), {(void*)managed_string(SCOPE_CAMERA)});
    return is_managed(go) ? component(go, "via.Camera") : nullptr;
}
} // namespace

void frame() {
    if (switches::off("scopelens") || !gun::is(RIFLE)) { g_camera.store(nullptr, std::memory_order_relaxed); return; }
    MO* cam = (MO*)g_camera.load(std::memory_order_relaxed);
    if (cam != nullptr && !is_managed(cam)) { cam = nullptr; g_camera.store(nullptr, std::memory_order_relaxed); }
    const float now = now_s();
    if (now - g_look_at >= LOOK_EVERY_S) {
        g_look_at = now;
        MO* const seen = find_camera();
        if (seen != cam) { cam = seen; g_camera.store(nullptr, std::memory_order_relaxed); }
    }
    if (cam == nullptr) return;
    static Call fov("via.Camera", "get_FOV", 0), aspect("via.Camera", "get_AspectRatio", 0);
    const float f = fov.number(cam, 0.0f), a = aspect.number(cam, 0.0f);
    g_fov.store(f, std::memory_order_relaxed);
    g_aspect.store(a > 0.1f ? a : 16.0f / 9.0f, std::memory_order_relaxed);
    static Call near_cut("via.Camera", "get_NearClipPlane", 0), far_cut("via.Camera", "get_FarClipPlane", 0);   // 2027-01-01: its own cut too
    g_near.store(near_cut.number(cam, 0.0f), std::memory_order_relaxed);
    g_far.store(far_cut.number(cam, 0.0f), std::memory_order_relaxed);
    if (g_patch == Patch::NONE) {
        const char* why = put_in();
        g_patch = why == nullptr ? Patch::PUT : Patch::REFUSED;
        if (why == nullptr) LOGI("%s scopelens: our jump is in front of REFramework's: the scope's camera keeps its own lens (%.1f degrees, %.2f wide)", TAG, f, a);
        else LOGW("%s scopelens: NOT in: %s. The scope has no zoom this run", TAG, why);
    }
    if (g_patch == Patch::PUT) g_camera.store(cam, std::memory_order_relaxed);
}

std::string state_json() {
    char b[200];
    std::snprintf(b, sizeof b, ",\"scopelens\":{\"patch\":%d,\"camera\":%s,\"fov\":%.2f,\"aspect\":%.3f,\"near\":%.3f,\"far\":%.0f,\"answers\":%u}", (int)g_patch, g_camera.load() != nullptr ? "true" : "false",
                  g_fov.load(), g_aspect.load(), g_near.load(), g_far.load(), g_answers.load());
    return b;
}

} // namespace vr8::scopelens
