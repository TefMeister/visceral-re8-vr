// spare.cpp -- see spare.h
#include "spare.h"

#include "bridge.h"
#include "gate.h"
#include "gunpick.h"
#include "holsters.h"
#include "jointwriter.h"
#include "paths.h"
#include "ready.h"
#include "sides.h"
#include "sparerule.h"
#include "switches.h"

#include <array>
#include <cmath>
#include <cstdio>

namespace vr8::spare {

namespace {
constexpr float LOOK_S = 0.25f;                            // as gun.cpp's look
constexpr const wchar_t* FILE_NAME = L"spare.txt";
constexpr const wchar_t* LEFT_MOUNTING = L"ri3008_Lefty";  // the Wolfsbane's: joint L_Wep
constexpr const char* SLOT = "Slot01";                     // app.EquipSlot: the left hand's
constexpr int SLOT_INDEX = 1;                              // ... its place in EquipOtherWeaponSlot
constexpr const char* EQUIP = "equipWeaponOther(app.WeaponCore, System.String, app.EquipSlot)";
constexpr const char* TAKE_OFF = "offEquipWeaponOther(app.EquipSlot)";

Now g_now;
uint32_t g_last = 0;              // the last spare, as spare.txt has it
bool g_file_read = false;
float g_looked = -1000.0f;
unsigned g_player_generation = ~0u, g_outs = 0, g_backs = 0, g_losses = 0;
bool g_asked = false;             // a request waits at the gate: a second press does not queue another

const char* name_of(uint32_t item) {
    const int i = sparerule::index_of(item);
    return i >= 0 ? sparerule::PISTOLS[i].name : "no gun";
}

void read_file() {
    if (g_file_read) return;
    g_file_read = true;
    if (FILE* f = _wfopen(paths::data(FILE_NAME).c_str(), L"r"); f != nullptr) {
        unsigned item = 0;
        if (std::fscanf(f, "%u", &item) == 1 && sparerule::index_of(item) >= 0) g_last = item;
        std::fclose(f);
    }
    LOGI("%s spare: the last one, from spare.txt: %s", TAG, g_last != 0 ? name_of(g_last) : "never one before");
}

void keep_last(uint32_t item) {
    if (item == 0 || item == g_last) return;
    g_last = item;
    if (FILE* f = _wfopen(paths::data(FILE_NAME).c_str(), L"w"); f != nullptr) { std::fprintf(f, "%u\n", item); std::fclose(f); }
}

MO* equip_controller() { return gunpick::player_part("get_equipController"); }

// the slot is an object of the game's own, kept in a static field (as the quick slots are: holsters.cpp)
MO* slot() {
    static MO* found = nullptr;
    if (is_managed(found)) return found;
    auto* td = API::get()->tdb()->find_type("app.EquipSlot");
    auto* f = td != nullptr ? td->find_field(SLOT) : nullptr;
    void* data = f != nullptr && f->is_static() ? f->get_data_raw(nullptr) : nullptr;
    found = data != nullptr ? *(MO**)data : nullptr;
    if (!is_managed(found)) { found = nullptr; LOGW("%s spare: app.EquipSlot.%s not found: no spare can be taken out", TAG, SLOT); }
    return found;
}

// inside a request of the gate only, and only while the spare is not out: what the game's slot lists then is stale (spare.h). One of the two
// pistols is cleared off it; anything else is the game's own left-hand thing: false = leave it be
bool clear_stale(MO* controller) {
    MO* list = field_obj(controller, "EquipOtherWeaponSlot");
    MO* there = nullptr;
    if (list == nullptr || !gunpick::call(list, "Get", {(void*)(intptr_t)SLOT_INDEX}, &there) || !is_managed(there)) return true;
    uint32_t item = 0;
    MO* work = dyn_ptr(there, "get_work");
    if (work != nullptr) dyn_value(work, "get_itemID", &item, sizeof item);
    if (sparerule::index_of(item) < 0) { LOGI("%s spare: the game has something of its own in the left hand's place (item %u): left alone", TAG, item); return false; }
    MO* now_there = nullptr;
    const bool ok = gunpick::call(list, "Set", {(void*)(intptr_t)SLOT_INDEX, nullptr}) && gunpick::call(list, "Get", {(void*)(intptr_t)SLOT_INDEX}, &now_there) && now_there == nullptr;
    LOGI("%s spare: the game still listed the %s in the left hand's place: %s", TAG, name_of(item), ok ? "cleared" : "COULD NOT BE CLEARED");
    return ok;
}
void ask_clear_stale() {
    gate::ask(gate::Kind::GunPick, []() { if (MO* controller = equip_controller(); controller != nullptr && !g_now.out) clear_stale(controller); });
}

Quat mul(Quat a, Quat b) {
    return {a.w * b.x + a.x * b.w + a.y * b.z - a.z * b.y, a.w * b.y - a.x * b.z + a.y * b.w + a.z * b.x,
            a.w * b.z + a.x * b.y - a.y * b.x + a.z * b.w, a.w * b.w - a.x * b.x - a.y * b.y - a.z * b.z};
}
Quat turn_of(const Vec3& deg) {   // the engine's order: y, x, z [measured, handpose.cpp]
    const float k = 3.14159265f / 360.0f;
    const Quat x{std::sin(deg.x * k), 0, 0, std::cos(deg.x * k)}, y{0, std::sin(deg.y * k), 0, std::cos(deg.y * k)}, z{0, 0, std::sin(deg.z * k), std::cos(deg.z * k)};
    return mul(mul(y, x), z);
}

// the gun's own right-hand mounting, mirrored; false = the game has none for it
bool mounting(MO* controller, uint32_t item, Vec3& p, Quat& q) {
    MO* param = nullptr;
    if (!gunpick::call(controller, "findEquipParamByID", {(void*)(uintptr_t)item, (void*)(uintptr_t)0}, &param) || !is_managed(param)) return false;
    const auto* at = (const Vec3*)field_data(param, "Position");
    const auto* turn = (const Vec3*)field_data(param, "Angle");
    if (at == nullptr || turn == nullptr || !std::isfinite(at->x) || !std::isfinite(turn->x) || length(*at) > 0.5f) return false;
    p = sides::mirrored_place(*at);
    q = sides::mirrored_turn(turn_of(*turn));
    return true;
}

void gone(const char* why) {
    if (!g_now.out) return;
    const unsigned next = g_now.generation + 1;
    const uint32_t item = g_now.item;
    g_now = Now{};
    g_now.item = item;
    g_now.generation = next;
    LOGI("%s spare: the %s is out of the left hand (%s)", TAG, name_of(item), why);
}

// made by the request gate
void take_out(uint32_t item, const char* who) {
    MO* controller = equip_controller();
    MO* core = gunpick::item_in_case(item);
    MO* at = slot();
    MO* name = managed_string(LEFT_MOUNTING);
    if (controller == nullptr || core == nullptr || at == nullptr || name == nullptr) {
        LOGW("%s spare: %s: the %s cannot come out (equip controller %s, the gun in the case %s, slot %s)", TAG, who, name_of(item), controller ? "yes" : "NO", core ? "yes" : "NO", at ? "yes" : "NO");
        return;
    }
    if (!clear_stale(controller)) return;
    Vec3 p{};
    Quat q{};
    const bool own = mounting(controller, item, p, q);
    if (!gunpick::call(controller, EQUIP, {(void*)core, (void*)name, (void*)at})) { LOGW("%s spare: %s: the game refused the %s as a second weapon", TAG, who, name_of(item)); return; }
    MO* mesh = field_obj(core, "Mesh");
    MO* object = mesh != nullptr ? dyn_ptr(mesh, "get_GameObject") : nullptr;
    MO* transform = object != nullptr ? dyn_ptr(object, "get_Transform") : nullptr;
    if (transform == nullptr) { LOGW("%s spare: %s: the %s was asked for and has no body: put back", TAG, who, name_of(item)); gunpick::call(controller, TAKE_OFF, {(void*)at}); return; }
    const bool placed = own && jointwriter::mount_item_now(transform, p, q);
    g_now.out = true;
    g_now.item = item;
    g_now.core = core;
    g_now.object = object;
    g_now.transform = transform;
    ++g_now.generation;
    ++g_outs;
    keep_last(item);
    LOGI("%s spare: %s: the %s is in the left hand (%s: %.3f %.3f %.3f, its right-hand mounting mirrored)", TAG, who, name_of(item), placed ? "placed" : "NOT PLACED: it sits as the Wolfsbane would", p.x, p.y, p.z);
}

void put_back(const char* who) {
    MO* controller = equip_controller();
    MO* at = slot();
    const bool ok = controller != nullptr && at != nullptr && gunpick::call(controller, TAKE_OFF, {(void*)at});
    if (!ok) { LOGW("%s spare: %s: the game did not take the %s back", TAG, who, name_of(g_now.item)); return; }
    ++g_backs;
    gone(who);
}

uint32_t right_hand_item(MO* controller) {
    uint32_t id = 0;
    return controller != nullptr && gunpick::call(controller, "get_equipWeaponIdRight", {}, nullptr, &id, sizeof id) ? id : 0;
}
} // namespace

const Now& now() { return g_now; }
bool mounting(uint32_t item, bool mirrored, Vec3& p, Quat& q) {
    MO* controller = equip_controller();
    if (controller == nullptr || !mounting(controller, item, p, q)) return false;
    if (!mirrored) { p = sides::mirrored_place(p); q = sides::mirrored_turn(q); }   // (the one above gives it mirrored: twice = as it was)
    return true;
}
uint32_t item_in_right_place() { return right_hand_item(equip_controller()); }
bool beside() { return g_now.out && !sides::flipped(); }

void frame() {
    const auto& player = ready::now();
    if (sides::left_handed() && g_now.out && !g_asked) press("the left-handed profile: the left hand is the gun hand");   // RE8-274: it goes back the proper way
    if (switches::off("spare") || player.player == nullptr) { gone(player.player == nullptr ? "no player: a load or the title" : "switched off"); g_now.item = 0; g_asked = false; return; }
    read_file();
    if (player.generation != g_player_generation) { g_player_generation = player.generation; g_looked = -1000.0f; g_asked = false; gone("another player: a load"); }
    if (g_now.out && !is_managed(g_now.transform)) { ++g_losses; gone("its body is gone"); }
    // the game moves the arms now: the spare is not drawn (sparerule.h). A controller laid down is no scene
    static sparerule::Scene scene;
    static unsigned scene_of = 0;
    if (scene_of != g_now.generation) { scene_of = g_now.generation; scene = {}; }
    const auto says = scene.step(g_now.out, bridge::live() && (bridge::flag(bridge::S_CUTSCENE) || !bridge::flag(bridge::S_CAN_USE_HANDS)), now_s());
    if (says != sparerule::Scene::Says::NOTHING) {
        const bool show = says == sparerule::Scene::Says::SHOW;
        dyn_ptr(g_now.object, "set_DrawSelf", {(void*)(uintptr_t)(show ? 1 : 0)});
        static int told = 0;
        if (told++ < 60) LOGI("%s spare: %s", TAG, show ? "the hands are the player's again: it is drawn" : "the game moves the hands: it is not drawn");
    }
    if (now_s() - g_looked < LOOK_S) return;
    g_looked = now_s();
    // after a load the player is there half a minute before its parts are: asking them then is an error line every look [seen 2026-12-30: 118 of them;
    // the hands' own flag was no help, it says yes by then]
    static unsigned awake = ~0u;
    if (awake != player.generation) { if (!gunpick::player_set_up()) return; awake = player.generation; }

    const uint32_t in_hand = right_hand_item(equip_controller());
    std::array<sparerule::State, 2> state{};
    for (size_t i = 0; i < state.size(); ++i) {
        const uint32_t item = sparerule::PISTOLS[i].item;
        state[i].carried = gunpick::item_in_case(item) != nullptr;
        state[i].in_right_hand = item == in_hand;
        for (int s = 0; s < holsters::SPOTS; ++s) state[i].in_holster = state[i].in_holster || holsters::slot_weapon(s) == item;
    }
    if (g_now.out) {
        bool equipped = false;
        if (in_hand == g_now.item) { ++g_losses; gone("the right hand has it now"); ask_clear_stale(); }
        else if (!is_managed(g_now.core) || !dyn_value(g_now.core, "get_isEquip", &equipped, sizeof equipped) || !equipped) { ++g_losses; gone("the game took it away"); ask_clear_stale(); }
    }
    const uint32_t was = g_now.item;
    g_now.item = sparerule::pick(state, g_last, g_now.out);
    if (g_now.out && g_now.item != was) { ++g_losses; const uint32_t next = g_now.item; g_now.item = was; gone("it is not carried any more"); g_now.item = next; }
    keep_last(g_now.item);
    if (g_now.item != was) LOGI("%s spare: the spare holster holds %s", TAG, g_now.item != 0 ? name_of(g_now.item) : "nothing: no LEMI or M1911 is left for it");
}

void pose() {
    static unsigned generation = ~0u;
    static MO* joint = nullptr;
    if (!g_now.out) return;
    if (generation != g_now.generation) { generation = g_now.generation; joint = jointwriter::joint_by_name(ready::now().transform, L"L_Wep"); }
    if (joint != nullptr) jointwriter::joint_local_now(joint, Vec3{0, 0, 0}, Quat{0, 0, 0, 1});
}

void press(const char* who) {
    if (switches::off("spare") || g_asked) return;
    const bool back = g_now.out;
    if (!back && sides::left_handed()) { LOGI("%s spare: %s: not in the left-handed profile yet (handed.h)", TAG, who); return; }
    if (!back && g_now.item == 0) { LOGI("%s spare: %s: the spare holster is empty", TAG, who); return; }
    g_asked = true;
    const uint32_t item = g_now.item;
    const std::string by = who;
    gate::ask(gate::Kind::GunPick, [back, item, by]() {
        g_asked = false;
        if (back) put_back(by.c_str());
        else take_out(item, by.c_str());
    });
}

std::string state_json() {
    char t[200];
    std::snprintf(t, sizeof t, ",\"spare\":{\"gun\":\"%s\",\"out\":%s,\"worked\":%s,\"last\":\"%s\",\"outs\":%u,\"backs\":%u,\"losses\":%u}", g_now.item != 0 ? name_of(g_now.item) : "",
                  g_now.out ? "true" : "false", g_now.out && sides::flipped() ? "true" : "false", g_last != 0 ? name_of(g_last) : "", g_outs, g_backs, g_losses);
    return t;
}

} // namespace vr8::spare
