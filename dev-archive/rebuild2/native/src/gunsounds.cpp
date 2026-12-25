// gunsounds.cpp -- see gunsounds.h
#include "gunsounds.h"

#include "base.h"
#include "gate.h"
#include "gun.h"
#include "partmove.h"
#include "paths.h"
#include "rack.h"
#include "ready.h"
#include "reload.h"
#include "switches.h"

#include <cmath>
#include <fstream>
#include <iterator>
#include <string>
#include <vector>

namespace vr8::gunsounds {

using namespace gunsoundsmath;
static_assert(BACK_AT == rack::FULL && PUMP_HOME_AT == rack::PUMP_HOME, "the sound and the work are one moment");

namespace {
constexpr float FILE_EVERY_S = 2.0f;       // how often gunsounds.txt is looked at
constexpr float BOLT_LIFT_DEG = 60.0f;     // partmove.cpp BOLT_TURN_DEG, without its sign
constexpr int MAX_LINES = 400;             // log lines of this part per run

Table g_table;
std::string g_file_text = "\x01";          // what the file held last time (a value no file can hold)
float g_file_at = -FILE_EVERY_S;
unsigned g_gun_generation = ~0u;
Stroke g_stroke;
Magazine g_magazine;
struct Stop { float at; uint32_t id; };
std::vector<Stop> g_stops;                 // sounds to cut, all of the gun in hand
int g_lines = 0;

Call& exists() { static Call c("via.wwise.WwiseContainer", "exists(System.UInt32)", 1); return c; }
Call& trigger() { static Call c("via.wwise.WwiseContainer", "trigger(System.UInt32)", 1); return c; }
Call& stop() { static Call c("via.wwise.WwiseContainer", "stopTriggered(System.UInt32)", 1); return c; }

const std::vector<Sound>* sounds_of(Moment m) {
    const gun::Now& g = gun::now();
    if (g.transform == nullptr || g.kind == nullptr) return nullptr;
    return g_table.find(gun_number(g.kind->id), m);
}

void read_file(float now) {
    if (now - g_file_at < FILE_EVERY_S) return;
    g_file_at = now;
    std::ifstream f(paths::data(L"gunsounds.txt"));
    const std::string text((std::istreambuf_iterator<char>(f)), std::istreambuf_iterator<char>());
    if (text == g_file_text) return;
    g_file_text = text;
    Table t;
    t.read(BUILT_IN);
    const int bad = t.read(text);
    g_table = t;
    LOGI("%s gunsounds: %d gun moments have a sound%s; %d line(s) of gunsounds.txt make no sense", TAG, (int)t.rows().size(), text.empty() ? " (built in, no gunsounds.txt)" : ", gunsounds.txt read", bad);
}

// inside the gate: the gun in hand's sound box, found anew every time
MO* box() { return component(gun::now().object, "app.WwiseContainerApp"); }

void play(Moment m, const Sound& s, unsigned generation) {
    const gun::Now& g = gun::now();
    if (g.generation != generation || g.kind == nullptr) return;   // another gun by now
    MO* b = box();
    bool knows = false;
    if (b != nullptr) exists().value(b, &knows, sizeof knows, {(void*)(uintptr_t)s.id});
    if (g_lines++ < MAX_LINES)
        LOGI("%s gunsounds: the %s: %s: %s (%u)%s", TAG, g.kind->name, MOMENT_NAME[(int)m], s.name.c_str(), s.id,
             b == nullptr ? ": NO SOUND BOX on the gun: silent" : knows ? " played" : ": the gun does NOT KNOW it: silent");
    if (!knows) return;
    for (size_t i = 0; i < g_stops.size(); ++i)   // the same sound still waits for its cut (a quick pump): cut it now, or that cut would hit the new one
        if (g_stops[i].id == s.id) { stop().ptr(b, {(void*)(uintptr_t)s.id}); g_stops.erase(g_stops.begin() + (ptrdiff_t)i); break; }
    trigger().ptr(b, {(void*)(uintptr_t)s.id});
    if (s.stop_ms > 0) g_stops.push_back({now_s() + (float)s.stop_ms * 0.001f, s.id});
}

void cut_due(float now) {
    for (size_t i = 0; i < g_stops.size();) {
        if (now < g_stops[i].at) { ++i; continue; }
        const uint32_t id = g_stops[i].id;
        const unsigned generation = gun::now().generation;
        g_stops.erase(g_stops.begin() + (ptrdiff_t)i);
        gate::ask(gate::Kind::GunSound, [id, generation]() {
            if (gun::now().generation != generation) return;
            if (MO* b = box()) stop().ptr(b, {(void*)(uintptr_t)id});
        });
    }
}
} // namespace

bool has(Moment m) {
    const auto* list = switches::off("gunsounds") ? nullptr : sounds_of(m);
    return list != nullptr && !list->empty();
}

void say(Moment m) {
    if (switches::off("gunsounds")) return;
    const gun::Now& g = gun::now();
    const auto* list = sounds_of(m);
    if (list == nullptr) {
        if (g.kind != nullptr && g_lines++ < MAX_LINES) LOGI("%s gunsounds: the %s: %s: no sound is known for it", TAG, g.kind->name, MOMENT_NAME[(int)m]);
        return;
    }
    for (const Sound& s : *list) gate::ask(gate::Kind::GunSound, [m, s, generation = g.generation]() { play(m, s, generation); });
}

void frame() {
    if (switches::off("gunsounds")) return;
    const float now = now_s();
    read_file(now);
    const gun::Now& g = gun::now();
    if (g.generation != g_gun_generation) {   // rule 7: another gun: nothing of the old one is waited for
        g_gun_generation = g.generation;
        g_stroke.reset();
        g_magazine.reset();
        g_stops.clear();
    }
    if (g.transform == nullptr || g.kind == nullptr) return;
    cut_due(now);
    const Part part = switches::off("partmove") ? Part::NONE : g.kind->bolt ? Part::BOLT : g.kind->pump ? Part::PUMP : g.kind->rack ? Part::SLIDE : Part::NONE;
    unsigned said = g_stroke.step(part, partmove::by_someone(), partmove::pulled(), std::fabs(partmove::lift_deg()) / BOLT_LIFT_DEG);
    // not while a cutscene or a grab has the hands: state_code() says "seated" then whatever is in them, and goes on after
    if (g.kind->reload == gun::Reload::MAG && !switches::off("reload") && ready::now().hands_are_players) said |= g_magazine.step(reload::state_code());
    for (int m = 0; m < (int)Moment::COUNT; ++m) if (said & bit((Moment)m)) say((Moment)m);
}

} // namespace vr8::gunsounds
