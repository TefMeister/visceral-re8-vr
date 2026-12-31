// pullread.cpp -- see pullread.h
#include "pullread.h"

#include "base.h"
#include "pullmath.h"
#include "switches.h"
#include "xrmini.h"

#include <windows.h>
#include <delayimp.h>

#include <atomic>
#include <cstdio>
#include <vector>

namespace vr8::pullread {

namespace {
constexpr const char* LIBRARY = "openxr_loader.dll";
constexpr const char* THEIR_ACTION = "trigger";
constexpr float FRESH_S = 0.5f;                     // an amount older than this is not "now"

struct Hand {
    std::atomic<float> pull{0.0f}, at{-100.0f};
    std::atomic<bool> down{false};
};
Hand g_hand[2];
std::atomic<float> g_fires{pullmath::FIRES_AT}, g_lets_go{pullmath::LETS_GO_AT};
std::atomic<xr::Handle> g_theirs{0}, g_ours{0};
xr::Path g_left = 0, g_right = 0;                    // the two hands, as the headset's library numbers them
std::atomic<int> g_bound{0}, g_refused{0}, g_asked{0};
bool g_in = false;
const char* g_why = "the loader's own file was not found";   // early() cannot log: install() says it
std::atomic<int> g_made{-9999};                      // the headset's answer to our own action; -9999 = not asked yet
bool g_told = false;

// the headset's library itself: never the old table entry (that is the loader's first-call stub: it would write itself back over ours)
template <class F> F real(const char* name) {
    HMODULE m = GetModuleHandleA(LIBRARY);
    return m == nullptr ? nullptr : reinterpret_cast<F>(GetProcAddress(m, name));
}

xr::Result __stdcall create_action(xr::Handle set, const xr::ActionCreateInfo* info, xr::Handle* action) {
    static auto next = real<xr::CreateActionFn>("xrCreateAction");
    if (next == nullptr) return -1;
    const xr::Result r = next(set, info, action);
    if (r < 0 || info == nullptr || action == nullptr || switches::off("pullread") || info->kind != xr::INPUT_BOOL || std::strcmp(info->name, THEIR_ACTION) != 0) return r;
    xr::ActionCreateInfo mine = *info;               // the same set, the same two hands
    mine.kind = xr::INPUT_FLOAT;
    strcpy_s(mine.name, "visceral_trigger_pull");
    strcpy_s(mine.shown_name, "Trigger pull");
    xr::Handle ours = 0;
    const xr::Result m = next(set, &mine, &ours);
    g_theirs = *action;
    g_ours = m < 0 ? 0 : ours;
    g_bound = 0;
    g_made = m;
    LOGI("%s pullread: %s (%d)", TAG, m < 0 ? "the headset's library refused an action of our own: the trigger stays yes / no" : "our own action for the pull amount is made", m);
    return r;
}

xr::Result __stdcall suggest(xr::Handle instance, const xr::SuggestedBindings* list) {
    static auto next = real<xr::SuggestFn>("xrSuggestInteractionProfileBindings");
    static auto path_of = real<xr::StringToPathFn>("xrStringToPath");
    if (next == nullptr) return -1;
    bool has_theirs = false;
    if (list != nullptr && list->bindings != nullptr && g_ours != 0 && path_of != nullptr)
        for (uint32_t i = 0; i < list->count; ++i) has_theirs = has_theirs || list->bindings[i].action == g_theirs;
    if (!has_theirs) return next(instance, list);
    xr::Path left_pull = 0, right_pull = 0;
    if (path_of(instance, "/user/hand/left", &g_left) < 0 || path_of(instance, "/user/hand/right", &g_right) < 0 ||
        path_of(instance, "/user/hand/left/input/trigger/value", &left_pull) < 0 || path_of(instance, "/user/hand/right/input/trigger/value", &right_pull) < 0)
        return next(instance, list);
    std::vector<xr::Binding> all(list->bindings, list->bindings + list->count);
    all.push_back({g_ours, left_pull});
    all.push_back({g_ours, right_pull});
    xr::SuggestedBindings more = *list;
    more.count = (uint32_t)all.size();
    more.bindings = all.data();
    const xr::Result r = next(instance, &more);
    if (r >= 0) { ++g_bound; return r; }
    ++g_refused;                                      // this kind of controller has no such trigger, or his own line is the bad one: his list, his answer
    return next(instance, list);
}

xr::Result __stdcall state_bool(xr::Handle session, const xr::StateGetInfo* info, xr::StateBool* state) {
    static auto next = real<xr::StateBoolFn>("xrGetActionStateBoolean");
    static auto next_float = real<xr::StateFloatFn>("xrGetActionStateFloat");
    if (next == nullptr) return -1;
    const xr::Result r = next(session, info, state);
    if (r < 0 || info == nullptr || state == nullptr || g_ours == 0 || info->action != g_theirs || next_float == nullptr) return r;
    const int hand = info->hand == g_left ? 0 : info->hand == g_right ? 1 : -1;
    if (hand < 0) return r;
    xr::StateGetInfo ask{xr::TYPE_STATE_GET, nullptr, g_ours, info->hand};
    xr::StateFloat how{xr::TYPE_STATE_FLOAT, nullptr, 0.0f, 0, 0, 0};
    if (next_float(session, &ask, &how) < 0 || how.active == 0) return r;   // asleep, or not bound: his own answer
    Hand& h = g_hand[hand];
    const float pull = pullmath::clean(how.now);
    const bool down = pullmath::pressed(pull, h.down, g_fires, g_lets_go);
    h.pull = pull;
    h.down = down;
    h.at = now_s();
    ++g_asked;
    state->now = down ? 1u : 0u;
    state->active = 1u;
    return r;
}

// the slot of `name` in `module`'s table for a library it loads late; nullptr = it does not use it that way
void** late_slot(HMODULE module, const char* library, const char* name) {
    auto* base = reinterpret_cast<unsigned char*>(module);
    const auto* dos = reinterpret_cast<const IMAGE_DOS_HEADER*>(base);
    if (dos->e_magic != IMAGE_DOS_SIGNATURE) return nullptr;
    const auto* nt = reinterpret_cast<const IMAGE_NT_HEADERS*>(base + dos->e_lfanew);
    const auto& dir = nt->OptionalHeader.DataDirectory[IMAGE_DIRECTORY_ENTRY_DELAY_IMPORT];
    if (nt->Signature != IMAGE_NT_SIGNATURE || dir.VirtualAddress == 0) return nullptr;
    for (auto* d = reinterpret_cast<const ImgDelayDescr*>(base + dir.VirtualAddress); d->rvaDLLName != 0; ++d) {
        if ((d->grAttrs & dlattrRva) == 0 || _stricmp(reinterpret_cast<const char*>(base + d->rvaDLLName), library) != 0) continue;
        const auto* names = reinterpret_cast<const IMAGE_THUNK_DATA*>(base + d->rvaINT);
        auto** slots = reinterpret_cast<void**>(base + d->rvaIAT);
        for (int i = 0; names[i].u1.AddressOfData != 0; ++i) {
            if (IMAGE_SNAP_BY_ORDINAL(names[i].u1.Ordinal)) continue;
            const auto* by = reinterpret_cast<const IMAGE_IMPORT_BY_NAME*>(base + names[i].u1.AddressOfData);
            if (std::strcmp(reinterpret_cast<const char*>(by->Name), name) == 0) return slots + i;
        }
    }
    return nullptr;
}

bool put(void** slot, void* ours) {
    DWORD was = 0;
    if (!VirtualProtect(slot, sizeof(void*), PAGE_READWRITE, &was)) return false;
    *slot = ours;
    VirtualProtect(slot, sizeof(void*), was, &was);
    return *slot == ours;
}
} // namespace

void early() {
    // praydog's file by its full path: Windows' own library has the same name
    wchar_t path[MAX_PATH]{};
    const DWORD n = GetModuleFileNameW(nullptr, path, MAX_PATH);
    if (n == 0 || n >= MAX_PATH) return;
    wchar_t* cut = wcsrchr(path, L'\\');
    if (cut == nullptr || wcscpy_s(cut + 1, MAX_PATH - (size_t)(cut + 1 - path), L"dinput8.dll") != 0) return;
    HMODULE module = GetModuleHandleW(path);
    if (module == nullptr) return;
    void** make = late_slot(module, LIBRARY, "xrCreateAction");
    void** bind = late_slot(module, LIBRARY, "xrSuggestInteractionProfileBindings");
    void** ask = late_slot(module, LIBRARY, "xrGetActionStateBoolean");
    if (make == nullptr || bind == nullptr || ask == nullptr) { g_why = "this loader does not reach the headset the way we know"; return; }
    // the question first, the making last: whatever fails in between, nothing of ours is asked for
    g_in = put(ask, reinterpret_cast<void*>(&state_bool)) && put(bind, reinterpret_cast<void*>(&suggest)) && put(make, reinterpret_cast<void*>(&create_action));
    if (!g_in) g_why = "the table could not be written";
}

void install() {
    if (switches::off("pullread")) return;
    if (!g_in) { LOGW("%s pullread: %s: the trigger stays yes / no", TAG, g_why); return; }
    const int made = g_made;
    if (made == -9999) LOGI("%s pullread: in the headset's table; its controls are not made yet", TAG);
    else LOGI("%s pullread: in the headset's table; our own action for the pull amount was made before this start (%d, %d kinds of controller bound)", TAG, made, (int)g_bound);
}

bool live(int hand) { return hand >= 0 && hand < 2 && now_s() - g_hand[hand].at < FRESH_S; }

float amount(int hand) {
    if (!live(hand)) return 0.0f;
    if (!g_told) { g_told = true; LOGI("%s pullread: the first pull amounts are in (%d kinds of controller bound, %d refused)", TAG, (int)g_bound, (int)g_refused); }
    return g_hand[hand].pull;
}

void rule(float fires_at, float lets_go_at) {
    g_fires = pullmath::sane(fires_at, pullmath::FIRES_AT);
    g_lets_go = pullmath::sane(lets_go_at, pullmath::LETS_GO_AT);
}

std::string state_json() {
    char t[200];
    std::snprintf(t, sizeof t, ",\"pull\":{\"in\":%s,\"live\":[%s,%s],\"at\":[%.3f,%.3f],\"down\":[%s,%s],\"bound\":%d,\"asked\":%d}", g_in ? "true" : "false", live(0) ? "true" : "false",
                  live(1) ? "true" : "false", g_hand[0].pull.load(), g_hand[1].pull.load(), g_hand[0].down ? "true" : "false", g_hand[1].down ? "true" : "false", (int)g_bound, (int)g_asked);
    return t;
}

} // namespace vr8::pullread
