// eject.cpp -- see eject.h
#include "eject.h"

#include "base.h"
#include "gun.h"
#include "switches.h"

#include <atomic>

namespace vr8::eject {

namespace {
constexpr int MAX_LINES = 40;

// ---- shared with the hook (rule 8: plain numbers only) -----------------------------------------------------------
std::atomic<void*> g_held_gun{nullptr};   // the gun core whose throw at the shot is held back (nullptr = none)
std::atomic<int> g_waiting{0};            // throws held back and not yet made by the hand
std::atomic<unsigned> g_skipped{0}, g_passed{0};
thread_local bool t_ours = false;         // our own call is under way: let it through

// ---- main thread only --------------------------------------------------------------------------------------------
bool g_hook_tried = false, g_hooked = false;
unsigned g_told_skipped = 0, g_thrown = 0;
int g_lines = 0;
void* g_last_gun = nullptr;

int pre_eject(int argc, void** argv, REFrameworkTypeDefinitionHandle*, unsigned long long) {
    if (t_ours || argc < 2 || argv == nullptr || argv[1] == nullptr) return REFRAMEWORK_HOOK_CALL_ORIGINAL;
    if (argv[1] != g_held_gun.load(std::memory_order_relaxed)) { g_passed.fetch_add(1, std::memory_order_relaxed); return REFRAMEWORK_HOOK_CALL_ORIGINAL; }
    g_skipped.fetch_add(1, std::memory_order_relaxed);
    g_waiting.store(1, std::memory_order_relaxed);   // one case in the gun, however often the game asks
    return REFRAMEWORK_HOOK_SKIP_ORIGINAL;
}
void post_nothing(void**, REFrameworkTypeDefinitionHandle, unsigned long long) {}

Call& eject_call() { static Call c("app.WeaponCore", "ejectCartridge", 0); return c; }
} // namespace

void frame() {
    if (!g_hook_tried) {
        g_hook_tried = true;
        auto* m = API::get()->tdb()->find_method("app.WeaponCore", "ejectCartridge");
        if (m != nullptr) { m->add_hook(pre_eject, post_nothing, false); g_hooked = true; }
        LOGI("%s eject: the game's spent-case throw (app.WeaponCore.ejectCartridge) is %s", TAG, g_hooked ? "watched: a pump or bolt gun's case waits for the hand" : "NOT FOUND: the case still flies at the shot");
    }
    const gun::Now& g = gun::now();
    void* held = !switches::off("eject") && g_hooked && g.core != nullptr && g.kind != nullptr && (g.kind->pump || g.kind->bolt) ? (void*)g.core : nullptr;
    if (held != g_last_gun) { g_last_gun = held; g_waiting.store(0, std::memory_order_relaxed); }   // another gun: no case of its own waits
    g_held_gun.store(held, std::memory_order_relaxed);
    const unsigned skipped = g_skipped.load(std::memory_order_relaxed);
    if (skipped != g_told_skipped && g_lines < MAX_LINES) {
        ++g_lines;
        LOGI("%s eject: the %s's case stays in the gun at the shot (held back %u so far; %u throws of other guns let through): it leaves when the part is worked", TAG, g.kind != nullptr ? g.kind->name : "gun", skipped, g_passed.load(std::memory_order_relaxed));
    }
    g_told_skipped = skipped;
}

bool waiting() { return g_waiting.load(std::memory_order_relaxed) != 0; }

void by_hand() {
    const gun::Now& g = gun::now();
    if (g.core == nullptr || g_waiting.exchange(0, std::memory_order_relaxed) == 0) return;
    t_ours = true;
    eject_call().ptr(g.core);
    t_ours = false;
    if (++g_thrown <= 10) LOGI("%s eject: the part is at the back: the spent case is thrown now (#%u)", TAG, g_thrown);
}

} // namespace vr8::eject
