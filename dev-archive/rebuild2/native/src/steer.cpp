// steer.cpp -- see steer.h
#include "steer.h"

#include "base.h"
#include "boltright.h"
#include "bridge.h"
#include "gun.h"
#include "leftgrip.h"
#include "puppet.h"
#include "ready.h"
#include "reload.h"
#include "switches.h"

#include <cmath>
#include <cstring>

namespace vr8::steer {

namespace {
constexpr float MIN_SOCKET_M = 0.05f;   // the script's own floor: a hold nearer the right hand than this gives no line to steer by
bool g_on = false;
const char* g_said = "";
} // namespace

void pose() {
    const auto& g = gun::now();
    Vec3 socket{};
    const char* why = nullptr;   // why not; nullptr = steer
    const leftgrip::Part part = leftgrip::docked();
    const bool on_mag = part == leftgrip::Part::MAG || part == leftgrip::Part::MAG_HC;
    if (switches::off("steer")) why = "switched off";
    else if (g.kind == nullptr || g.transform == nullptr || g.kind->shape != gun::Shape::LONG) why = "no long gun in hand";
    else if (g.left) why = "the gun is in the left hand: steering by the right one is not built yet (RE8-274)";
    else if (!ready::now().hands_are_players) why = "the hands are not the player's";
    else if (puppet::on()) why = "the app places a hand";
    else if (part != leftgrip::Part::GRIP && !on_mag) why = "the left hand is not on the gun's front or its magazine";
    else if (on_mag && (!reload::mag_seated() || reload::state_code() != 0)) why = "the magazine is on its way out: the right hand steers";
    else if (boltright::active()) why = "the right hand works the bolt: the rifle is the left controller's";
    else if (gun::game_reloads()) why = "the game's own reload plays";
    else if (!leftgrip::dock_socket(socket) || !std::isfinite(socket.x) || !std::isfinite(socket.y) || !std::isfinite(socket.z)) why = "the docked hand's place is not known this frame";
    else if (length(socket) < MIN_SOCKET_M) why = "the hold is too near the right hand to steer by";
    g_on = why == nullptr;
    bridge::write(bridge::S_STEER_ON, g_on ? 1.0f : 0.0f);
    if (g_on) {
        bridge::write(bridge::S_STEER_SOCKET, socket.x);
        bridge::write((bridge::Slot)(bridge::S_STEER_SOCKET + 1), socket.y);
        bridge::write((bridge::Slot)(bridge::S_STEER_SOCKET + 2), socket.z);
    }
    const char* say = g_on ? "on" : why;
    if (std::strcmp(say, g_said) != 0) {   // one line when it changes
        g_said = say;
        if (g_on) LOGI("%s steer: the left hand steers the %s by its %s (its hold %.1f cm from the right hand: %.3f %.3f %.3f)", TAG, g.kind->name, on_mag ? "magazine" : "front", length(socket) * 100.0f, socket.x, socket.y, socket.z);
        else LOGI("%s steer: the right hand alone (%s)", TAG, why);
    }
}

bool on() { return g_on; }

} // namespace vr8::steer
