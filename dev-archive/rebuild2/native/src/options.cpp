// options.cpp -- see options.h
#include "options.h"

#include "base.h"
#include "bridge.h"
#include "optionsfile.h"
#include "optionsmath.h"
#include "paths.h"
#include "poolshow.h"
#include "ready.h"
#include "roomscreen.h"
#include "switches.h"

#include <algorithm>
#include <cmath>
#include <cstdio>

namespace vr8::options {

namespace {
using namespace roomscreen;
constexpr const wchar_t* FILES[(int)File::COUNT] = {L"smooth.txt", L"rumble.txt", L"steadylight.txt"};
constexpr const char* FILE_NAMES[(int)File::COUNT] = {"smooth.txt", "rumble.txt", "steadylight.txt"};
constexpr int TRIES = 20;                                // a file that cannot be written is tried again this often, half a second apart

// the pieces, from poolshow::OPTIONS_FIRST on
constexpr int ENTRY_FIRST = poolshow::OPTIONS_FIRST, STRIP_FIRST = ENTRY_FIRST + PAGES_MOST, BAR_FIRST = STRIP_FIRST + ROWS_MOST, KNOB_FIRST = BAR_FIRST + ROWS_MOST;
static_assert(KNOB_FIRST + ROWS_MOST == poolshow::OPTIONS_FIRST + poolshow::OPTIONS, "poolshow.h keeps exactly this screen's pieces");

Screen g_screen;
bool g_open = false, g_letting_go = false, g_test_was = false;
struct Button { bool was = true; bool pressed(bool down) { const bool p = down && !was; was = down; return p; } };
Button g_a, g_b, g_x, g_y;
unsigned g_generation = 0;
int g_opens = 0, g_writes = 0;
Vec3 g_anchor{}, g_right{1, 0, 0}, g_up{0, 1, 0}, g_toward{0, 0, 1};   // room space
float g_size = 1.0f;
float g_entry_lift[PAGES_MOST] = {}, g_row_lift[ROWS_MOST] = {}, g_pose_at = -1.0f;
// what still has to be written
bool g_changed[ROW_COUNT] = {};
float g_was_value[ROW_COUNT] = {};
float g_write_at = -1.0f, g_told_at = -100.0f;
int g_tries = 0;

Vec3 head() { return {bridge::read_at(bridge::S_HMD_AT, 0), bridge::read_at(bridge::S_HMD_AT, 1), bridge::read_at(bridge::S_HMD_AT, 2)}; }

// the sheet stands where the head looks now, level, and faces the eyes
bool take_place() {
    const Vec3 eyes = head();
    const Quat turn{bridge::read_at(bridge::S_HMD_TURN, 0), bridge::read_at(bridge::S_HMD_TURN, 1), bridge::read_at(bridge::S_HMD_TURN, 2), bridge::read_at(bridge::S_HMD_TURN, 3)};
    if (!std::isfinite(eyes.x) || !std::isfinite(turn.w)) return false;
    Vec3 ahead = rotate(turn, {0, 0, -1});
    ahead.y = 0.0f;
    if (length(ahead) < 0.2f) {                          // looking straight down or up: the way the top of the head points
        const Vec3 top = rotate(turn, {0, 1, 0});
        ahead = scaled({top.x, 0.0f, top.z}, rotate(turn, {0, 0, -1}).y < 0.0f ? 1.0f : -1.0f);
        if (length(ahead) < 0.2f) return false;
    }
    float at[3] = {AWAY_M, DOWN_M * 100.0f, 1.0f};
    poolshow::numbers("optionsat", at, 3);
    g_size = std::clamp(at[2], 0.3f, 3.0f);
    g_anchor = eyes + scaled(unit(ahead), std::clamp(at[0], 0.3f, 3.0f)) + Vec3{0.0f, -at[1] * 0.01f, 0.0f};
    g_toward = unit(eyes - g_anchor);
    g_right = unit(cross({0, 1, 0}, g_toward));
    g_up = cross(g_toward, g_right);
    return true;
}

int pieces_ready() {
    int n = 0;
    for (int i = poolshow::OPTIONS_SHEET; i < poolshow::OPTIONS_FIRST + poolshow::OPTIONS; ++i) n += poolshow::panel_ready(i) ? 1 : 0;
    return n;
}

// the changed numbers into their files; false = something could not be written (it stays to be written)
bool write_changes() {
    bool all = true;
    for (int f = 0; f < (int)File::COUNT; ++f) {
        std::string text;
        bool any = false;
        for (int i = 0; i < ROW_COUNT; ++i) any = any || (g_changed[i] && (int)ROWS[i].file == f);
        if (!any) continue;
        const std::wstring path = paths::data(FILES[f]);
        bool ok = load(path, text);
        if (ok) {
            for (int i = 0; i < ROW_COUNT; ++i)
                if (g_changed[i] && (int)ROWS[i].file == f) text = with_number(text, ROWS[i].word, value_at(ROWS[i], g_screen.place[i]));
            ok = store(path, text);
        }
        if (!ok) { all = false; continue; }
        ++g_writes;
        for (int i = 0; i < ROW_COUNT; ++i) {
            if (!g_changed[i] || (int)ROWS[i].file != f) continue;
            g_changed[i] = false;
            const float now = value_at(ROWS[i], g_screen.place[i]);
            LOGI("%s options: %s / %s: %g -> %g (written: %s %s %g)", TAG, PAGES[ROWS[i].page].name, ROWS[i].label, g_was_value[i], now, FILE_NAMES[f], ROWS[i].word, now);
            g_was_value[i] = now;
        }
    }
    return all;
}

void write_step(float now, bool at_once) {
    if (g_write_at < 0.0f || (!at_once && now < g_write_at)) return;
    if (write_changes()) { g_write_at = -1.0f; g_tries = 0; return; }
    g_write_at = now + WRITE_AFTER_S;
    if (++g_tries < TRIES) return;
    LOGW("%s options: a settings file could not be written %d times: the change is let go", TAG, g_tries);
    std::fill(g_changed, g_changed + ROW_COUNT, false);
    g_write_at = -1.0f;
    g_tries = 0;
}

void read_values() {
    std::string text[(int)File::COUNT];
    for (int f = 0; f < (int)File::COUNT; ++f)
        if (!load(paths::data(FILES[f]), text[f])) LOGW("%s options: %s is there and cannot be read: its settings show their defaults", TAG, FILE_NAMES[f]);
    std::string all;
    for (int i = 0; i < ROW_COUNT; ++i) {
        const Row& r = ROWS[i];
        float v = r.none;
        number_in(text[(int)r.file], r.word, v);
        g_screen.place[i] = place_of(r, v);
        g_was_value[i] = v;
        char one[80];
        std::snprintf(one, sizeof one, "%s%s %g", i ? ", " : "", r.label, v);
        all += one;
    }
    LOGI("%s options: read: %s", TAG, all.c_str());
}

void open(const char* how) {
    const int ready = pieces_ready(), want = 1 + poolshow::OPTIONS;
    const bool tell = now_s() - g_told_at > 5.0f;
    if ((ready < want || !take_place()) && tell) g_told_at = now_s();
    if (ready < want) { if (tell) LOGI("%s options: asked for (%s), but %d of its %d pieces are still in the making", TAG, how, want - ready, want); return; }
    if (!take_place()) { if (tell) LOGI("%s options: asked for (%s), but where the head looks is not known", TAG, how); return; }
    write_step(now_s(), true);                           // a change of the last opening that still waits
    read_values();
    g_screen.opened();
    std::fill(g_entry_lift, g_entry_lift + PAGES_MOST, 0.0f);
    std::fill(g_row_lift, g_row_lift + ROWS_MOST, 0.0f);
    g_open = true;
    ++g_opens;
    bridge::pulse(1, 0.3f);
    LOGI("%s options: opened (%d, %s) at %.2f %.2f %.2f in the room", TAG, g_opens, how, g_anchor.x, g_anchor.y, g_anchor.z);
}

void shut(const char* why) {
    if (!g_open) return;
    g_open = false;
    g_letting_go = true;
    write_step(now_s(), true);
    bridge::pulse(1, 0.3f);
    LOGI("%s options: shut (%s)", TAG, why);
}

// which part of the model each piece shows on this frame
void show_parts() {
    auto one = [](int piece, int part) { poolshow::PartSet p; p.set(part); poolshow::parts(piece, p); };
    for (int i = 0; i < PAGE_COUNT; ++i) one(ENTRY_FIRST + i, part_entry(i, i == g_screen.page));
    for (int n = 0; n < rows_of(g_screen.page); ++n) {
        const int r = row_at(g_screen.page, n);
        one(STRIP_FIRST + n, part_row(r, n == g_screen.lit[g_screen.page], g_screen.place[r]));
        one(BAR_FIRST + n, PART_BAR);
        one(KNOB_FIRST + n, ROWS[r].kind == Kind::SLIDER ? PART_KNOB : PART_MARK);
    }
}
} // namespace

bool has_buttons() { return g_open || g_letting_go; }

void frame() {
    const float now = now_s();
    const auto& player = ready::now();
    const bool on = !switches::off("options") && !switches::off("tablets") && !switches::off("pool");   // (tablets off: poolshow does not read tablets.txt)
    const bool live = on && bridge::live() && bridge::flag(bridge::S_ACTIVE) && player.player != nullptr;
    const bool a = bridge::flag(bridge::S_R_A), b = bridge::flag(bridge::S_R_B), x = bridge::flag(bridge::S_L_X), y = bridge::flag(bridge::S_L_Y);
    const bool a_now = g_a.pressed(a), b_now = g_b.pressed(b), x_now = g_x.pressed(x), y_now = g_y.pressed(y);
    if (live && player.hands_are_players) poolshow::want_panels(poolshow::OPTIONS_SHEET, 1 + poolshow::OPTIONS);   // made ahead of the first time
    float line = 0.0f;
    const bool test = live && poolshow::numbers("options", &line, 1) == 1 && line > 0.5f;
    const bool pause = live && bridge::flag(bridge::S_PAUSE_UP);

    if (g_open) {
        if (!live) shut("the headset, the controllers or the player went away");
        else if (player.generation != g_generation) shut("a load");
        else if (b_now || x_now) shut(b_now ? "B" : "X");
        else if (!test && !pause) shut("the pause menu went away");
    } else if (live && !g_letting_go) {
        if (pause && y_now) open("Y in the pause menu");
        else if (test && !g_test_was) open("the test line in tablets.txt");
        g_generation = player.generation;
    }
    if (!test || g_open) g_test_was = test;              // (a test line that came before the pieces were ready opens it when they are)
    if (g_letting_go && !a && !b && !x && !y) g_letting_go = false;

    if (g_open) {
        const auto did = g_screen.step(bridge::read_at(bridge::S_RAW_LX, 0), bridge::read_at(bridge::S_RAW_LX, 1), bridge::read_at(bridge::S_RAW_RX, 0),
                                       bridge::read_at(bridge::S_RAW_RX, 1), a_now, now);
        if (did.did == Screen::Did::CHANGED) { g_changed[did.row] = true; g_write_at = now + WRITE_AFTER_S; g_tries = 0; }
        if (did.did == Screen::Did::CHANGED || did.did == Screen::Did::MOVED) bridge::pulse(1, 0.3f);
        show_parts();
    }
    write_step(now, false);
    bridge::write(bridge::S_OPTIONS, has_buttons() && live ? 1.0f : 0.0f);
}

void pose() {
    if (!g_open) return;
    Vec3 at{};
    Quat turn{};
    if (!to_world(g_anchor, g_right, g_up, g_toward, at, turn)) return;
    const Vec3 wr = rotate(turn, {1, 0, 0}), wu = rotate(turn, {0, 1, 0}), wt = rotate(turn, {0, 0, 1});
    const float k = POINT_M * g_size, now = now_s(), lift_step = std::clamp((now - g_pose_at) / LIFT_S, 0.0f, 1.0f);
    g_pose_at = now;
    // a spot in picture points from the sheet's middle and a height over the sheet in metres, in the world
    auto place = [&](float x, float y, float over) { return at + scaled(wr, x * k) + scaled(wu, y * k) + scaled(wt, over * g_size); };
    auto lift = [&](float& l, bool lit) { l = lit ? std::min(1.0f, l + lift_step) : std::max(0.0f, l - lift_step); return l; };
    const float part = k * 1000.0f;                      // the model has 1 mm to a picture point
    poolshow::panel(poolshow::OPTIONS_SHEET, at, turn, {SHEET_W * k, SHEET_H * k, 1.0f});
    for (int i = 0; i < PAGE_COUNT; ++i) {
        const float l = lift(g_entry_lift[i], i == g_screen.page), s = part * (1.0f + LIT_GROW * l);
        const Spot e = entry_spot(i);
        poolshow::panel(ENTRY_FIRST + i, place(e.x, e.y, PLATE_M + LIT_M * l), turn, {s, s, s});
    }
    for (int n = 0; n < rows_of(g_screen.page); ++n) {
        const int r = row_at(g_screen.page, n);
        const float l = lift(g_row_lift[n], n == g_screen.lit[g_screen.page]), grow = 1.0f + LIT_GROW * l, s = part * grow, over = PLATE_M + LIT_M * l;
        const Spot strip = row_spot(n);
        poolshow::panel(STRIP_FIRST + n, place(strip.x, strip.y, over), turn, {s, s, s});
        const bool slider = ROWS[r].kind == Kind::SLIDER;
        if (const float full = filled(ROWS[r], g_screen.place[r]); slider && full > 0.0f)
            poolshow::panel(BAR_FIRST + n, place(strip.x + bar_spot().x * grow, strip.y, over + BAR_M), turn, {s * full, s, s});
        const Spot m = slider ? knob_spot(ROWS[r], g_screen.place[r]) : mark_spot(g_screen.place[r]);
        poolshow::panel(KNOB_FIRST + n, place(strip.x + m.x * grow, strip.y + m.y * grow, over + KNOB_M), turn, {s, s, s});
    }
}

std::string state_json() {
    char t[260];
    std::snprintf(t, sizeof t, ",\"options\":{\"open\":%s,\"opens\":%d,\"ready\":%d,\"of\":%d,\"pause\":%s,\"page\":%d,\"row\":%d,\"writes\":%d,\"to_write\":%s,\"at\":[%.3f,%.3f,%.3f],\"places\":[",
                  g_open ? "true" : "false", g_opens, pieces_ready(), 1 + poolshow::OPTIONS, bridge::flag(bridge::S_PAUSE_UP) ? "true" : "false", g_screen.page, g_screen.row(), g_writes,
                  g_write_at >= 0.0f ? "true" : "false", g_anchor.x, g_anchor.y, g_anchor.z);
    std::string out = t;
    for (int i = 0; i < ROW_COUNT; ++i) out += (i ? "," : "") + std::to_string(g_screen.place[i]);
    return out + "]}";
}

} // namespace vr8::options
