// nodock.cpp -- see nodock.h
#include "nodock.h"

#include "gun.h"
#include "leftgrip.h"
#include "ready.h"

#include <windows.h>
#include <psapi.h>

#include <atomic>

namespace vr8::nodock {

namespace {
constexpr int FAKE_JOINT = 0;   // the joint index answered instead of the left wrist: the root

std::atomic<bool> g_on{false};
std::atomic<uint32_t> g_hash{0};          // the left hand IK's HashJoint2, read on the main thread
std::atomic<uint64_t> g_faked{0};
uintptr_t g_ref_lo = 0, g_ref_hi = 0;     // REFramework's own module (dinput8.dll): only its asks are answered
bool g_was_on = false;
bool g_follow_reload = true;              // F-592: false only by the robot tests
bool g_hooked = false;
thread_local bool t_fake = false;

int pre(int argc, void** argv, REFrameworkTypeDefinitionHandle*, unsigned long long ret_addr) {
    t_fake = false;
    if (!g_on.load(std::memory_order_relaxed) || g_ref_lo == 0 || ret_addr < g_ref_lo || ret_addr >= g_ref_hi) return REFRAMEWORK_HOOK_CALL_ORIGINAL;
    const uint32_t want = g_hash.load(std::memory_order_relaxed);
    if (argc < 3 || want == 0 || (uint32_t)(uintptr_t)argv[2] != want) return REFRAMEWORK_HOOK_CALL_ORIGINAL;
    t_fake = true;
    return REFRAMEWORK_HOOK_CALL_ORIGINAL;
}

void post(void** ret_val, REFrameworkTypeDefinitionHandle, unsigned long long) {
    if (!t_fake) return;
    t_fake = false;
    *ret_val = (void*)(uintptr_t)FAKE_JOINT;
    g_faked.fetch_add(1, std::memory_order_relaxed);
}
} // namespace

void install() {
    if (g_hooked) return;
    g_hooked = true;
    HMODULE h = GetModuleHandleW(L"dinput8.dll");
    MODULEINFO mi{};
    if (h != nullptr && GetModuleInformation(GetCurrentProcess(), h, &mi, sizeof mi)) {
        g_ref_lo = (uintptr_t)mi.lpBaseOfDll;
        g_ref_hi = g_ref_lo + mi.SizeOfImage;
    }
    if (g_ref_lo == 0) { LOGW("%s nodock: REFramework's module was not found: praydog's dock stays on", TAG); return; }
    auto* m = API::get()->tdb()->find_method("via.motion.Motion", "getJointIndexByNameHash");
    if (m == nullptr) { LOGW("%s nodock: via.motion.Motion.getJointIndexByNameHash was not found: praydog's dock stays on", TAG); return; }
    m->add_hook(pre, post, false);
    LOGI("%s nodock: hooked; praydog's left-hand dock is off while a gun is in hand", TAG);
}

void frame() {
    // the hash is read here, on the main thread, from the left hand IK leftgrip.cpp found
    uint32_t hash = 0;
    if (MO* ik = leftgrip::ik_left(); ik != nullptr) {
        if (void* p = field_data(ik, "<HashJoint2>k__BackingField"); p != nullptr) hash = *(uint32_t*)p;
    }
    g_hash.store(hash, std::memory_order_relaxed);
    // F-592: not while the game's own reload plays (a shotgun's, on a tap of B): the loader then puts the left hand where the
    // reload motion has it against the gun, and with joint 0 answered that place is the feet: the arm pointed there for 3.2 s
    const bool on = g_hooked && hash != 0 && gun::now().transform != nullptr && ready::now().hands_are_players && !(g_follow_reload && gun::game_reloads());
    g_on.store(on, std::memory_order_relaxed);
    if (on != g_was_on) {
        g_was_on = on;
        LOGI("%s nodock: praydog's left-hand dock is %s (%llu asks answered with the root so far)", TAG, on ? "OFF" : "allowed",
             (unsigned long long)g_faked.load());
    }
}

bool on() { return g_on.load(std::memory_order_relaxed); }
void follow_reload(bool on) { g_follow_reload = on; }

} // namespace vr8::nodock
