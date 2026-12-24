// reloadhook.cpp -- see reloadhook.h
#include "reloadhook.h"

#include "base.h"

#include <atomic>

namespace vr8::reloadhook {

namespace {
bool g_hook_tried = false;
std::atomic<bool> g_block{false};          // read by the hook: the game's own reload is skipped
std::atomic<unsigned> g_blocked_n{0};
thread_local bool t_blocked = false;

// ---- the game's own reload request, skipped for our guns (rule 8: one flag read, one count) ---------------------
int pre_reload_request(int, void**, REFrameworkTypeDefinitionHandle*, unsigned long long) {
    t_blocked = g_block.load(std::memory_order_relaxed);
    if (!t_blocked) return REFRAMEWORK_HOOK_CALL_ORIGINAL;
    g_blocked_n.fetch_add(1, std::memory_order_relaxed);
    return REFRAMEWORK_HOOK_SKIP_ORIGINAL;
}
void post_reload_request(void** ret, REFrameworkTypeDefinitionHandle, unsigned long long) {
    if (t_blocked && ret != nullptr) *ret = nullptr;
    t_blocked = false;
}
} // namespace

void place() {
    if (g_hook_tried) return;
    g_hook_tried = true;
    auto* tdb = API::get()->tdb();
    int n = 0;
    for (const char* t : {"app.PlayerGun", "app.PlayerGunFPS", "app.PlayerGunPl2001", "app.PlayerGunPl2001FPS", "app.WeaponGunCore"}) {
        auto* td = tdb->find_type(t);
        if (td == nullptr) continue;
        for (const char* name : {"tryReload", "requestReload"}) {
            auto* m = td->find_method(name);
            if (m == nullptr || m->get_declaring_type() != td) continue;
            m->add_hook(pre_reload_request, post_reload_request, false);
            ++n;
            LOGI("%s reload: hooked %s.%s (the game's own reload, skipped for a gun reloaded by hand)", TAG, t, name);
        }
    }
    if (n == 0) LOGW("%s reload: no tryReload / requestReload found: the game's own reload stays on", TAG);
}

void block(bool on) { g_block.store(on, std::memory_order_relaxed); }
unsigned blocked() { return g_blocked_n.load(std::memory_order_relaxed); }

} // namespace vr8::reloadhook
