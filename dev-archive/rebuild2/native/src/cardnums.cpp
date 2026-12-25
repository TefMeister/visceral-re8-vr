// cardnums.cpp -- see cardnums.h
#include "cardnums.h"

#include "ammo.h"
#include "gun.h"
#include "gunpick.h"
#include "switches.h"

#include <algorithm>
#include <cstdio>

namespace vr8::cardnums {

namespace {
struct Line {
    uint32_t item = 0;
    Kind kind = Kind::NONE;
    int loaded = -1, carried = -1;         // -1 = not known
    cardnumsmath::Parts parts;
};
Line g_line[CARDS];
bool g_on = false, g_open = false;
float g_read_at = -1000.0f;

std::string text(const Line& l) {
    auto one = [](int n) { return n < 0 ? std::string("-") : std::to_string(n); };
    return l.parts.none() ? "" : l.kind == Kind::GUN ? one(l.loaded) + " + " + one(l.carried) : one(l.carried);
}

Line read(const Card& c) {
    Line l;
    l.item = c.item;
    l.kind = c.kind;
    if (c.item == 0 || c.kind == Kind::NONE) return l;
    MO* item = c.kind == Kind::COUNT ? nullptr : gunpick::item_in_case(c.item);
    if (c.kind == Kind::BY_ITEM) {
        auto* td = is_managed(item) ? item->get_type_definition() : nullptr;
        l.kind = td == nullptr || td->is_derived_from("app.WeaponMeleeCore") ? Kind::NONE : td->is_derived_from("app.WeaponGunCore") ? Kind::GUN : Kind::COUNT;
    }
    if (l.kind == Kind::GUN && item != nullptr) { l.loaded = ammo::loaded_in(item); l.carried = ammo::carried_for(item); }
    if (l.kind == Kind::COUNT) l.carried = ammo::carried_of(c.item);
    l.parts = cardnumsmath::line(l.kind, l.loaded, l.carried);
    return l;
}

// one line per opening, and the check that needs nobody: the gun in hand told by its item must say what the gun itself says
void say() {
    std::string all;
    for (const Line& l : g_line) if (l.item != 0) all += (all.empty() ? "" : ", ") + std::to_string(l.item) + " (" + gunpick::name_of_item(l.item) + ") " + (text(l).empty() ? "no line" : text(l));
    LOGI("%s cardnums: %s", TAG, all.empty() ? "no card holds anything" : all.c_str());
    uint32_t in_hand = 0;
    MO* work = dyn_ptr(gun::now().core, "get_work");
    if (work == nullptr || !dyn_value(work, "get_itemID", &in_hand, sizeof in_hand) || in_hand == 0) return;
    for (const Line& l : g_line) {
        if (l.item != in_hand || l.kind != Kind::GUN) continue;
        const int loaded = ammo::loaded(), carried = ammo::carried();
        if (loaded == l.loaded && carried == l.carried) LOGI("%s cardnums: the gun in hand says the same: %d + %d", TAG, loaded, carried);
        else LOGW("%s cardnums: the gun in hand says %d + %d, its card %s", TAG, loaded, carried, text(l).c_str());
    }
}
} // namespace

void frame(const Card* cards, int n, bool open) {
    g_on = !switches::off("cardnums") && !poolshow::setting("cardmesh").empty();   // no cards of our own: no numbers
    if (!g_on) return;
    n = std::min(n, CARDS);
    poolshow::want_panels(poolshow::NUMBERS_FIRST, n);
    const bool opened = open && !g_open;
    g_open = open;
    if (open) {
        const bool due = opened || now_s() - g_read_at >= READ_EVERY_S;
        if (due) g_read_at = now_s();
        for (int i = 0; i < CARDS; ++i) {
            const Card c = i < n ? cards[i] : Card{};
            if (due || c.item != g_line[i].item) g_line[i] = read(c);
        }
        if (opened) say();
    }
    for (int i = 0; i < n; ++i) poolshow::parts(poolshow::NUMBERS_FIRST + i, g_line[i].parts);   // (a call to the game only for what changed)
}

void show(int i, const Vec3& at, const Quat& turn, const Vec3& scale, const Vec3& toward) {
    if (!g_on || i < 0 || i >= CARDS || g_line[i].parts.none()) return;
    const Vec3 ahead{at.x + toward.x * AHEAD_M, at.y + toward.y * AHEAD_M, at.z + toward.z * AHEAD_M};
    poolshow::panel(poolshow::NUMBERS_FIRST + i, ahead, turn, scale);
}

std::string state_json() {
    std::string out = ",\"cardnums\":{\"on\":" + std::string(g_on ? "true" : "false") + ",\"lines\":[";
    int ready = 0;
    for (int i = 0; i < CARDS; ++i) { out += (i ? ",\"" : "\"") + text(g_line[i]) + "\""; ready += poolshow::panel_ready(poolshow::NUMBERS_FIRST + i) ? 1 : 0; }
    return out + "],\"ready\":" + std::to_string(ready) + "}";
}

} // namespace vr8::cardnums
