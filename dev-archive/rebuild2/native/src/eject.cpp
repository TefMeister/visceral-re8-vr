// eject.cpp -- see eject.h
#include "eject.h"

#include "base.h"
#include "gun.h"
#include "ready.h"
#include "switches.h"

#include <atomic>
#include <set>
#include <string>

namespace vr8::eject {

namespace {
constexpr int MAX_LINES = 40;

// ---- shared with the hook (rule 8: plain numbers only) -----------------------------------------------------------
std::atomic<void*> g_held_gun{nullptr};   // the gun core whose throw at the shot is held back (nullptr = none)
std::atomic<unsigned> g_skipped{0}, g_passed{0};
thread_local bool t_ours = false;         // our own call is under way: let it through

// ---- main thread only --------------------------------------------------------------------------------------------
bool g_hook_tried = false, g_hooked = false;
unsigned g_told_skipped = 0, g_thrown = 0;
int g_lines = 0;
std::set<std::string> g_case_in;          // the guns (by id) with a spent case in them: fired, the part not worked since
unsigned g_player_generation = ~0u;

int pre_eject(int argc, void** argv, REFrameworkTypeDefinitionHandle*, unsigned long long) {
    if (t_ours || argc < 2 || argv == nullptr || argv[1] == nullptr) return REFRAMEWORK_HOOK_CALL_ORIGINAL;
    if (argv[1] != g_held_gun.load(std::memory_order_relaxed)) { g_passed.fetch_add(1, std::memory_order_relaxed); return REFRAMEWORK_HOOK_CALL_ORIGINAL; }
    g_skipped.fetch_add(1, std::memory_order_relaxed);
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
    if (ready::now().generation != g_player_generation) { g_player_generation = ready::now().generation; g_case_in.clear(); }   // a load: the old player's cases
    // with the part not ours to work (its switches off) nobody would ever throw it: the game's own throw is let through then
    void* held = !switches::off("eject") && !switches::off("rack") && !switches::off("partmove") && g_hooked && g.core != nullptr && g.kind != nullptr && (g.kind->pump || g.kind->bolt) ? (void*)g.core : nullptr;
    g_held_gun.store(held, std::memory_order_relaxed);
    const unsigned skipped = g_skipped.load(std::memory_order_relaxed);
    if (skipped != g_told_skipped && g_lines < MAX_LINES) {
        ++g_lines;
        LOGI("%s eject: the %s's case stays in the gun at the shot (held back %u so far; %u throws of other guns let through): it leaves when the part is worked", TAG, g.kind != nullptr ? g.kind->name : "gun", skipped, g_passed.load(std::memory_order_relaxed));
    }
    g_told_skipped = skipped;
}

void shot() {
    const gun::Now& g = gun::now();
    if (g.kind != nullptr && g_held_gun.load(std::memory_order_relaxed) != nullptr) g_case_in.insert(g.kind->id);
}
bool case_in() { const gun::Now& g = gun::now(); return g.kind != nullptr && g_case_in.count(g.kind->id) != 0; }

void by_hand() {
    const gun::Now& g = gun::now();
    if (g.core == nullptr || g.kind == nullptr || g_case_in.erase(g.kind->id) == 0) return;
    t_ours = true;
    eject_call().ptr(g.core);
    t_ours = false;
    if (++g_thrown <= 10) LOGI("%s eject: the part is at the back: the spent case is thrown now (#%u)", TAG, g_thrown);
}

} // namespace vr8::eject
