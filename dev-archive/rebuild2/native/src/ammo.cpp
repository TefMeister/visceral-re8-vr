// ammo.cpp -- see ammo.h
#include "ammo.h"

#include "base.h"
#include "gun.h"
#include "ready.h"

#include <algorithm>
#include <cstring>
#include <vector>

namespace vr8::ammo {

namespace {
// a method by its name AND how many parameters it takes, looked for up the type's parents (the gun has reload() and
// reload(int); getBulletItemID() and getBulletItemID(int): the bare name found the wrong one in b178, 2026-10-18)
API::Method* overload(MO* o, const char* name, uint32_t params) {
    if (!is_managed(o)) return nullptr;
    if (std::strchr(name, '(') != nullptr) {   // a full signature (gunpick.cpp's rule)
        for (auto* td = o->get_type_definition(); td != nullptr; td = td->get_parent_type())
            if (API::Method* m = td->find_method(name); m != nullptr && m->get_num_params() == params) return m;
        return nullptr;
    }
    for (auto* td = o->get_type_definition(); td != nullptr; td = td->get_parent_type())
        for (API::Method* m : td->get_methods())
            if (m != nullptr && m->get_num_params() == params && std::strcmp(m->get_name(), name) == 0) return m;
    return nullptr;
}

// called through REFramework's checked invoke: false when it threw or is missing; the result's first bytes in `out`
bool call(MO* o, const char* name, std::vector<void*> args, void* out = nullptr, size_t size = 0) {
    API::Method* m = overload(o, name, (uint32_t)args.size());
    if (m == nullptr) return false;
    auto r = m->invoke(o, args);
    if (r.exception_thrown) return false;
    if (out != nullptr && size <= r.bytes.size()) std::memcpy(out, r.bytes.data(), size);
    return true;
}

MO* core() { const auto& g = gun::now(); return is_managed(g.core) ? g.core : nullptr; }
MO* work() { return dyn_ptr(core(), "get_work"); }

MO* inventory() {
    MO* inv = dyn_ptr(API::get()->get_managed_singleton("app.InventoryManager"), "get_activeInventory");
    if (inv == nullptr) inv = component(ready::now().player, "app.Inventory");
    return inv;
}

uint32_t bullet_of(MO* gun) {
    uint32_t id = 0;
    if (!call(gun, "getBulletItemID", {}, &id, sizeof id) || id == 0) {
        id = 0;
        dyn_value(dyn_ptr(gun, "get_work"), "get_includeItemID", &id, sizeof id);
    }
    return id;
}
uint32_t bullet_item() { return bullet_of(core()); }
} // namespace

int loaded_in(MO* gun) {
    int n = -1;
    MO* w = dyn_ptr(gun, "get_work");
    if (w != nullptr && dyn_value(w, "get_includeStackSize", &n, sizeof n)) return n;
    return -1;
}
int carried_for(MO* gun) { return carried_of(bullet_of(gun)); }
int loaded() { return loaded_in(core()); }

int capacity() {
    int n = -1;
    if (call(work(), "getMaxIncludeStackSize", {}, &n, sizeof n) && n >= 0) return n;
    n = -1;
    call(core(), "getMaxIncludeStackSize", {}, &n, sizeof n);
    return n;
}

uint32_t bullet() { return bullet_item(); }
int carried() { return carried_of(bullet_item()); }
int carried_of(uint32_t id) {
    MO* inv = inventory();
    int n = -1;
    if (id == 0 || inv == nullptr || !call(inv, "getTotalStackSize", {(void*)(uintptr_t)id, nullptr, nullptr}, &n, sizeof n)) return -1;
    return n;
}

bool set_loaded(int rounds) {
    MO* w = work();
    if (w == nullptr) { static bool told = false; if (!told) { told = true; LOGW("%s ammo: the gun has no item record: its rounds cannot be set", TAG); } return false; }
    return call(w, "set_includeStackSize", {(void*)(intptr_t)std::max(0, rounds)});
}

int fill_from_carried() {
    const int before = loaded();
    if (!call(core(), "reload", {})) { LOGW("%s ammo: the gun's own reload() is missing or threw", TAG); return 0; }
    const int after = loaded();
    LOGI("%s ammo: the game's reload(): loaded %d -> %d, carried now %d", TAG, before, after, carried());
    return after - before;
}

int load_from_carried(int n) {
    static Call reload_n("app.WeaponGunCore", "reload(System.Int32)", 1);   // by its signature: the plain name finds reload() first (seen 2026-12-19)
    const int before = loaded();
    MO* c = core();
    if (c == nullptr) return 0;
    reload_n.ptr(c, {(void*)(intptr_t)n});
    const int after = loaded();
    LOGI("%s ammo: the game's reload(%d): loaded %d -> %d, carried now %d", TAG, n, before, after, carried());
    return after - before;
}

Added add_rounds(uint32_t id, int n, int* made_says) {
    MO* im = API::get()->get_managed_singleton("app.InventoryManager");
    MO* inv = inventory();
    MO* made = nullptr;
    if (inv == nullptr || !call(im, "createItemCore(System.UInt32, System.Int32, System.UInt32, System.Int32)",
                                {(void*)(uintptr_t)id, (void*)(intptr_t)n, nullptr, nullptr}, &made, sizeof made) || !is_managed(made)) return Added::NOT_MADE;
    MO* w = dyn_ptr(made, "get_work");
    if (!is_managed(w)) return Added::NOT_MADE;
    int in_it = -1;
    call(w, "get_stackSize", {}, &in_it, sizeof in_it);
    if (in_it > 0 && in_it < n) call(w, "set_stackSize", {(void*)(intptr_t)n});
    if (made_says != nullptr) *made_says = in_it;
    return call(inv, "addItem(app.ItemCore.InstanceWork, System.Boolean, System.Boolean, System.Boolean)", {w, nullptr, nullptr, nullptr}) ? Added::OK : Added::REFUSED;
}

int give_to_carried(uint32_t id, int n) {
    if (n <= 0 || id == 0) return 0;
    const int before = carried_of(id);
    if (before < 0) return 0;
    const Added how = add_rounds(id, n);
    const int after = carried_of(id);
    const int went = after > before ? std::min(n, after - before) : 0;
    LOGI("%s ammo: %d round(s) of kind %u back onto the carried ammo: %d -> %d%s", TAG, n, id, before, after,
         went == n ? "" : how == Added::NOT_MADE ? " (the item could NOT BE MADE)" : how == Added::REFUSED ? " (the case REFUSED it)" : " (NOT ALL COUNTED)");
    return went;
}

void tell_display() {
    MO* handler = field_obj(core(), "ReloadHandler");
    if (handler != nullptr) call(handler, "Invoke", {});
}

} // namespace vr8::ammo
