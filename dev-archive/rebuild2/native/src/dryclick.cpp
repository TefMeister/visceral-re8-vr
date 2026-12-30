// dryclick.cpp -- see dryclick.h
#include "dryclick.h"

#include "ammo.h"
#include "base.h"
#include "boltright.h"
#include "bridge.h"
#include "gateload.h"
#include "gun.h"
#include "gunfoley.h"
#include "gunsounds.h"
#include "paths.h"
#include "rack.h"
#include "ready.h"
#include "sides.h"
#include "switches.h"

#include <mmsystem.h>
#pragma comment(lib, "winmm.lib")

#include <fstream>
#include <iterator>
#include <vector>

namespace vr8::dryclick {

namespace {
constexpr int MAX_LINES = 60;
gunsoundsmath::Dry g_dry;
int g_lines = 0;
unsigned g_clicks = 0, g_left_to_the_game = 0;

// read once and kept: Windows plays it from this memory while the game goes on
const std::vector<char>& wav() {
    static const std::vector<char> bytes = [] {
        std::ifstream f(paths::data(L"sfx\\dry_click.wav"), std::ios::binary);
        std::vector<char> b((std::istreambuf_iterator<char>(f)), std::istreambuf_iterator<char>());
        LOGI("%s dryclick: sfx/dry_click.wav: %s (%u bytes)", TAG, b.empty() ? "NOT FOUND: an empty gun stays silent" : "read", (unsigned)b.size());
        return b;
    }();
    return bytes;
}

const char* why(bool blocked) {
    if (rack::pump_due()) return "its pump or bolt is due";
    if (blocked) return "it is open";
    if (rack::due()) return "its rack is due";
    return "it is empty";
}
} // namespace

void frame() {
    if (switches::off("dryclick")) return;
    const gun::Now& g = gun::now();
    const auto& player = ready::now();
    const bool blocked = bridge::flag(bridge::S_BLOCK_FIRE);   // this frame's word: rack, breech and gateload have run
    const bool can = player.hands_are_players && !player.screen_open && g.transform != nullptr && g.kind != nullptr && g.kind->reload != gun::Reload::NONE &&
                     !(gateload::ours() && blocked) && !boltright::active();
    const auto says = g_dry.step(bridge::flag(sides::gun_hand().trigger), can, blocked, can ? ammo::loaded() : -1, gunfoley::shot_sounds(), now_s());
    if (says == gunsoundsmath::Dry::Says::NOTHING) return;
    if (says == gunsoundsmath::Dry::Says::GAME_SPOKE) {
        ++g_left_to_the_game;
        if (g_lines++ < MAX_LINES) LOGI("%s dryclick: the %s: %s: the game played a sound of its own for this press: ours stays quiet (#%u)", TAG, g.kind->name, why(blocked), g_left_to_the_game);
        return;
    }
    const bool own = gunsounds::has(gunsounds::Moment::DRY);
    if (own) gunsounds::say(gunsounds::Moment::DRY);
    else if (!wav().empty()) PlaySoundA(wav().data(), nullptr, SND_MEMORY | SND_ASYNC | SND_NODEFAULT);
    if (++g_clicks; g_lines++ < MAX_LINES) LOGI("%s dryclick: the %s: %s: click (%s, #%u)", TAG, g.kind->name, why(blocked), own ? "the gun's own" : "dry_click.wav", g_clicks);
}

void click_for_spare() {
    if (switches::off("dryclick") || wav().empty()) return;
    PlaySoundA(wav().data(), nullptr, SND_MEMORY | SND_ASYNC | SND_NODEFAULT);
    if (++g_clicks; g_lines++ < MAX_LINES) LOGI("%s dryclick: the spare in the left hand: it is empty: click (#%u)", TAG, g_clicks);
}

} // namespace vr8::dryclick
