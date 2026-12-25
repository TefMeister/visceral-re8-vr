// gunfoley.cpp -- see gunfoley.h
#include "gunfoley.h"

#include "base.h"
#include "gateload.h"
#include "gun.h"
#include "gunsoundsmath.h"
#include "ready.h"
#include "switches.h"

#include <atomic>
#include <string>

namespace vr8::gunfoley {

namespace {
constexpr unsigned UPPER_BODY = 1;         // the player's motion layer the weapon sounds follow
constexpr int MAX_LINES = 60;
constexpr float LOOK_EVERY_S = 1.0f;

// ---- shared with the hook (rule 8: plain numbers only) -----------------------------------------------------------
std::atomic<void*> g_players{nullptr};     // the player's own WwiseWeaponMotionSequence; nullptr = nothing is touched
std::atomic<bool> g_quiet{false}, g_shot{false};
std::atomic<unsigned> g_skipped{0}, g_shot_passed{0};

// ---- main thread only --------------------------------------------------------------------------------------------
bool g_hook_tried = false;
unsigned g_player_generation = ~0u, g_told = 0;
MO* g_motion = nullptr;
float g_look_at = 0.0f;                    // when the player's parts are asked for again
int g_lines = 0;

int pre(int argc, void** argv, REFrameworkTypeDefinitionHandle*, unsigned long long) {
    if (argc < 2 || argv == nullptr || argv[1] == nullptr || argv[1] != g_players.load(std::memory_order_relaxed)) return REFRAMEWORK_HOOK_CALL_ORIGINAL;
    if (g_quiet.load(std::memory_order_relaxed)) { g_skipped.fetch_add(1, std::memory_order_relaxed); return REFRAMEWORK_HOOK_SKIP_ORIGINAL; }
    if (g_shot.load(std::memory_order_relaxed)) g_shot_passed.fetch_add(1, std::memory_order_relaxed);
    return REFRAMEWORK_HOOK_CALL_ORIGINAL;
}
void post_nothing(void**, REFrameworkTypeDefinitionHandle, unsigned long long) {}

void place_hooks() {
    if (g_hook_tried) return;
    g_hook_tried = true;
    int n = 0;
    if (auto* type = API::get()->tdb()->find_type("app.WwiseWeaponMotionSequence"))
        for (auto* m : type->get_methods()) {
            if (m == nullptr) continue;
            const std::string name = m->get_name();
            if (name == "weaponTrigger" || name == "manualTrigger") { m->add_hook(pre, post_nothing, false); ++n; }
        }
    LOGI("%s gunfoley: %d of the game's weapon-sound calls are watched (4 expected)", TAG, n);
}

unsigned upper_motion() {
    static Call get_layer("via.motion.Motion", "getLayer", 1);
    static Call motion_id("via.motion.TreeLayer", "get_MotionID", 0);
    unsigned id = 0;
    MO* layer = is_managed(g_motion) ? get_layer.ptr(g_motion, {(void*)(uintptr_t)UPPER_BODY}) : nullptr;
    return layer != nullptr && motion_id.value(layer, &id, sizeof id) ? id : 0;
}
} // namespace

void frame() {
    if (switches::off("gunfoley")) return;
    place_hooks();
    const auto& player = ready::now();
    if (player.generation != g_player_generation) {
        g_player_generation = player.generation;
        g_motion = nullptr;
        g_players.store(nullptr, std::memory_order_relaxed);
        g_look_at = 0.0f;
    }
    // the player object is there before its parts are [measured 2026-12-25: both missing at first, both there in play]: asked again until found
    if (player.player != nullptr && (g_motion == nullptr || g_players.load(std::memory_order_relaxed) == nullptr) && now_s() >= g_look_at) {
        g_look_at = now_s() + LOOK_EVERY_S;
        g_motion = component(player.player, "via.motion.Motion");
        g_players.store((void*)component(player.player, "app.WwiseWeaponMotionSequence"), std::memory_order_relaxed);
        if (g_motion != nullptr && g_players.load(std::memory_order_relaxed) != nullptr && g_lines++ < MAX_LINES)
            LOGI("%s gunfoley: the player's motion and weapon sounds are found", TAG);
    }
    const gun::Now& g = gun::now();
    const bool gun_out = g.transform != nullptr && g.kind != nullptr;
    const unsigned motion = gun_out ? upper_motion() : 0;
    const bool hand_worked = gun_out && (g.kind->pump || g.kind->bolt) && !switches::off("rack") && !switches::off("partmove");
    // only while the hands are the player's: in a cutscene, or with the headset off, the game keeps every sound of its own
    g_quiet.store(player.hands_are_players && gunsoundsmath::quiet(hand_worked, gateload::active(), motion), std::memory_order_relaxed);
    g_shot.store(gunsoundsmath::shot_motion(motion), std::memory_order_relaxed);
    const unsigned skipped = g_skipped.load(std::memory_order_relaxed);
    if (skipped != g_told && g_lines++ < MAX_LINES)
        LOGI("%s gunfoley: the %s: %u of the game's own handling sound(s) kept quiet in motion %u (%u so far)", TAG, gun_out ? g.kind->name : "gun", skipped - g_told, motion, skipped);
    g_told = skipped;
}

unsigned shot_sounds() { return g_shot_passed.load(std::memory_order_relaxed); }

} // namespace vr8::gunfoley
