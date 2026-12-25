// journal.cpp -- see journal.h
#include "journal.h"

#include "bridge.h"
#include "gate.h"
#include "gunpick.h"
#include "journalstep.h"
#include "padpress.h"
#include "switches.h"

#include <cstdio>
#include <vector>

namespace vr8::journal {

namespace {
using journalstep::Answer;
using journalstep::Does;

// the game numbers a name by its murmur3-32 (UTF-16, seed 0xFFFFFFFF)
constexpr uint32_t SUB_MENU = 0x2fcffe1cu;           // "SubMenu": the screen, its group and its button
constexpr uint32_t IS_PERMIT_SUB_MENU = 0x7c8b74b5u; // "IsPermitSubMenu", as the game's own starting values hold it [measured in the files]
constexpr int FILES_PAGE = 0;                        // app.GUISubMenu.MenuIndex.Binder; the map is 1
constexpr float LOOK_EVERY_S = 0.1f;                 // screen_up() asks the game this often
constexpr float TURN_EVERY_S = 0.05f;                // ... and the turn looks at the open screen

journalstep::Turn g_turn;
float g_turn_look_at = -1000.0f, g_button_at = -1.0f;
bool g_up = false;
float g_up_asked_at = -1000.0f;
unsigned g_asked = 0, g_opened = 0, g_files = 0;
const char* g_last = "";

void* num(uint32_t v) { return (void*)(uintptr_t)v; }
MO* one(const char* singleton) { return API::get()->get_managed_singleton(singleton); }
MO* gui() { return one("app.GUIManager"); }

int yes_no(MO* o, const char* method, std::vector<void*> args = {}) {   // 1 / 0, -1 = could not be asked
    uint8_t v = 0;
    return o != nullptr && gunpick::call(o, method, args, nullptr, &v, sizeof v) ? (v != 0 ? 1 : 0) : -1;
}
int flag(MO* o, const char* field) {
    const void* p = field_data(o, field);
    return p != nullptr ? (*(const uint8_t*)p != 0 ? 1 : 0) : -1;
}

API::Field* static_field(const char* type, const char* name) {
    auto* td = API::get()->tdb()->find_type(type);
    auto* f = td != nullptr ? td->find_field(name) : nullptr;
    return f != nullptr && f->is_static() ? f : nullptr;
}
int paused() {
    static API::Field* bits = static_field("app.PauseProxy", "PauseRequestBits");
    const void* p = bits != nullptr ? bits->get_data_raw(nullptr) : nullptr;
    return p != nullptr ? (*(const uint64_t*)p != 0 ? 1 : 0) : -1;
}
// app.PauseType keeps one object per kind of pause in its static fields
MO* pause_kind() {
    static API::Field* kind = static_field("app.PauseType", "InGamePartialNoMenu");
    void* p = kind != nullptr ? kind->get_data_raw(nullptr) : nullptr;
    MO* o = p != nullptr ? *(MO**)p : nullptr;
    return is_managed(o) ? o : nullptr;
}
bool pause(bool on) {
    static API::Method* ask_it = API::get()->tdb()->find_method("app.GlobalService", "requestPause");
    static API::Method* let_go = API::get()->tdb()->find_method("app.GlobalService", "requestReleasePause");
    MO* kind = pause_kind();
    if (kind == nullptr || ask_it == nullptr || let_go == nullptr || ask_it->get_num_params() != 2 || let_go->get_num_params() != 1) return false;
    const auto r = on ? ask_it->invoke(nullptr, {(void*)kind, num(1)}) : let_go->invoke(nullptr, {(void*)kind});
    return !r.exception_thrown;
}

journalstep::Asked look() {
    journalstep::Asked a;
    MO* g = gui();
    MO* touch = one("app.InteractManager");
    a.up = yes_no(g, "isShowingGUIGroup", {num(SUB_MENU)});
    a.restrained = yes_no(g, "isRestrain", {num(SUB_MENU)});
    a.looking_at_item = touch != nullptr ? (field_obj(touch, "DetailSearchObject") != nullptr ? 1 : 0) : -1;
    a.at_a_gimmick = flag(touch, "<isNowGimmickOccupation>k__BackingField");
    a.paused = paused();
    a.permitted = yes_no(one("app.ContentVariablesManager"), "getBoolValue", {num(IS_PERMIT_SUB_MENU)});
    const int system = flag(g, "<isEnableSystemFlow>k__BackingField"), play = flag(g, "<isEnableInGameFlow>k__BackingField"),
              fade = flag(g, "<isEnableFadeFlow>k__BackingField"), event = flag(g, "<isEnableConsecutiveEventFlow>k__BackingField");
    a.in_play = system < 0 || play < 0 || fade < 0 || event < 0 ? -1 : (system == 0 && play == 1 && fade == 0 && event == 0 ? 1 : 0);
    return a;
}

void press_button(const char* who, const char* why) {
    g_last = why;
    LOGI("%s journal: %s: %s: the game's own map button pressed instead", TAG, who, why);
    padpress::press(padpress::Button::MAP);
    g_button_at = now_s();
}

// made by the gate
void open(const std::string& who) {
    const auto a = look();
    const Answer answer = journalstep::may_open(a);
    LOGI("%s journal: %s: up %d, item view %d, gimmick %d, paused %d, story lets it %d, in play %d, held shut %d (-1 = could not ask): %s", TAG, who.c_str(), a.up,
         a.looking_at_item, a.at_a_gimmick, a.paused, a.permitted, a.in_play, a.restrained, journalstep::words(answer));
    g_last = journalstep::words(answer);
    if (answer == Answer::CANNOT_ASK) { press_button(who.c_str(), "a question could not be asked"); return; }
    if (answer != Answer::OPEN) { bridge::pulse(0, 0.2f); return; }
    // everything found before the pause is asked for, so a missing piece never leaves the game standing still
    MO *handle = nullptr, *driver = nullptr, *order = nullptr;
    if (!gunpick::call(gui(), "createGUI", {num(SUB_MENU), num(0)}, &handle)) { press_button(who.c_str(), "createGUI could not be called"); return; }
    if (!is_managed(handle)) { g_last = "the game gave no screen"; LOGI("%s journal: the game gave no screen (createGUI gave nothing): nothing opened", TAG); return; }
    if (!gunpick::call(handle, "get_driver", {}, &driver) || !is_managed(driver) || !gunpick::call(driver, "get_order", {}, &order) || !is_managed(order) || pause_kind() == nullptr) {
        press_button(who.c_str(), "the screen came without its order or the pause has no name");
        return;
    }
    if (!pause(true)) { press_button(who.c_str(), "the pause could not be asked for"); return; }
    if (!gunpick::call(order, "show(System.Boolean)", {num(0)})) {
        pause(false);
        press_button(who.c_str(), "show(false) could not be called, the pause let go");
        return;
    }
    ++g_opened;
    g_turn.start(now_s());
    LOGI("%s journal: the map / journal screen asked for, the way the game's own scripts do it", TAG);
}

MO* screen() {   // the open screen's app.GUISubMenu, found anew each time (rule 7: nothing of the game's is kept)
    MO *handle = nullptr, *driver = nullptr;
    if (!gunpick::call(gui(), "findGUI", {num(SUB_MENU)}, &handle) || !is_managed(handle)) return nullptr;
    return gunpick::call(handle, "get_driver", {}, &driver) && is_managed(driver) ? driver : nullptr;
}

// made by the gate: what a click on the Files tab does
void turn() {
    static Call cursor("via.gui.ScrollList", "set_CursorIndex", 1), choice("via.gui.ScrollList", "set_SelectedIndex", 1);
    MO* s = screen();
    MO* list = s != nullptr ? field_obj(s, "<scrollList>k__BackingField") : nullptr;
    if (list == nullptr || yes_no(s, "canChange") != 1) { LOGI("%s journal: the page could not be turned after all", TAG); return; }
    cursor.ptr(list, {num(FILES_PAGE)});
    choice.ptr(list, {num(FILES_PAGE)});
    const bool ok = gunpick::call(s, "scrollListSelectionChanged", {});
    LOGI("%s journal: turned to the Files page (scrollListSelectionChanged %s)", TAG, ok ? "called" : "missing or threw");
}

void follow() {
    const float now = now_s();
    if (!g_turn.running || now - g_turn_look_at < TURN_EVERY_S) return;
    g_turn_look_at = now;
    MO* s = screen();                          // it is there from createGUI on; it SHOWS once its status says enabled
    MO* status = nullptr;
    const bool up = s != nullptr && gunpick::call(s, "get_status", {}, &status) && yes_no(status, "get_isEnabled") == 1;
    // the page number means something only while a page is there (0 is also what it starts with)
    const void* page = up && field_obj(s, "<currentContentHandle>k__BackingField") != nullptr ? field_data(s, "<lastIndex>k__BackingField") : nullptr;
    const bool was_seen = g_turn.seen;
    const Does d = g_turn.step(up, page != nullptr ? *(const int32_t*)page : -1, up && yes_no(s, "canChange") == 1, now);
    if (!was_seen && g_turn.seen) LOGI("%s journal: the screen is up %.2f s after it was asked for", TAG, now - g_turn.asked_at);
    switch (d) {
    case Does::NOTHING: break;
    case Does::TURN: gate::ask(gate::Kind::Screen, []() { turn(); }); break;
    case Does::ON_FILES: ++g_files; g_last = "on the Files page"; LOGI("%s journal: the Files page is up %.2f s after the ask", TAG, now - g_turn.asked_at); break;
    case Does::CLOSED: g_last = "shut before the Files page"; LOGI("%s journal: the screen was shut before the Files page came", TAG); break;
    case Does::WOULD_NOT_TURN: g_last = "the page did not turn"; LOGW("%s journal: the page did not turn: the map stays up", TAG); break;
    case Does::NEVER_CAME:
        g_last = "the screen never came";
        LOGW("%s journal: the screen did not come within %.0f s: the pause is let go", TAG, journalstep::Turn::COME_S);
        // (only when the game agrees it is not there: with the screen up, the pause is the screen's own to let go)
        gate::ask(gate::Kind::Screen, []() { if (yes_no(gui(), "isShowingGUIGroup", {num(SUB_MENU)}) != 1) pause(false); });
        break;
    }
}
} // namespace

void ask(const char* who) {
    ++g_asked;
    gate::ask(gate::Kind::Screen, [name = std::string(who)]() {
        if (switches::off("journal")) press_button(name.c_str(), "switched off in off.txt");
        else open(name);
    });
}

bool screen_up() {
    const float now = now_s();
    if (now - g_up_asked_at < LOOK_EVERY_S) return g_up;
    g_up_asked_at = now;
    g_up = yes_no(gui(), "isShowingGUIGroup", {num(SUB_MENU)}) == 1;
    return g_up;
}

void frame() {
    follow();
    if (g_button_at < 0.0f) return;            // the button's way: did the screen come (said once a press)
    const float t = now_s() - g_button_at;
    if (screen_up()) LOGI("%s journal: the map / journal is up %.2f s after the button", TAG, t);
    else if (t >= journalstep::Turn::COME_S) LOGW("%s journal: no map / journal within %.0f s of the button", TAG, journalstep::Turn::COME_S);
    else return;
    g_button_at = -1.0f;
}

std::string state_json() {
    char t[200];
    std::snprintf(t, sizeof t, ",\"journal\":{\"asked\":%u,\"opened\":%u,\"files\":%u,\"up\":%s,\"last\":\"%.80s\"}", g_asked, g_opened, g_files, g_up ? "true" : "false", g_last);
    return t;
}

} // namespace vr8::journal
