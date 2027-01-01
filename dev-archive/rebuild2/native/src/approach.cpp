// approach.cpp -- see approach.h
#include "approach.h"

#include "gun.h"
#include "jointwriter.h"
#include "leftgrip.h"
#include "puppet.h"
#include "ready.h"
#include "reload.h"
#include "sides.h"
#include "switches.h"
#include "zonenear.h"

#include <algorithm>
#include <cmath>
#include <cstdio>

namespace vr8::approach {

namespace {
constexpr float MIN_SHIFT_M = 0.0003f;     // a shift under a third of a millimetre and under MIN_TURN is not written
constexpr float MIN_TURN = 0.0005f;        // (the turn's x y z part)
constexpr float MAX_SHIFT_M = 0.30f;       // past this the keys are a file gone wrong: not written
constexpr int MAX_LINES = 200;
const char* const PREFIX = "near-";

std::string g_move, g_spot, g_row;         // what the hand is on this frame ("" = nothing)
float g_depth = 0.0f, g_frame = 0.0f;
int g_steps = 0;
bool g_live = false, g_wrote = false;
Vec3 g_shift{0, 0, 0};
Quat g_turn{0, 0, 0, 1};                   // the keys' turn at the frame (2026-12-17: reported for the app's hand too)
Vec3 g_dir{0, 0, 0};                       // the side the app's hand comes from, as puppet uses it
int g_lines = 0;
std::string g_said_row;
const char* g_read_in = "";                // the shape the depth was read in: "anim" (the grip animation zone), "grip" (a zone with nodes), "ball" (a plain row), "app"

Call& tf_position() { static Call c("via.Transform", "get_Position", 0); return c; }
Call& tf_rotation() { static Call c("via.Transform", "get_Rotation", 0); return c; }

Quat qmul(Quat a, Quat b) {
    return {a.w * b.x + a.x * b.w + a.y * b.z - a.z * b.y, a.w * b.y - a.x * b.z + a.y * b.w + a.z * b.x,
            a.w * b.z + a.x * b.y - a.y * b.x + a.z * b.w, a.w * b.w - a.x * b.x - a.y * b.y - a.z * b.z};
}
Quat qnorm(Quat q) {
    const float n = std::sqrt(q.x * q.x + q.y * q.y + q.z * q.z + q.w * q.w);
    return n > 1e-6f ? Quat{q.x / n, q.y / n, q.z / n, q.w / n} : Quat{0, 0, 0, 1};
}

const char* row_of(leftgrip::Part p) {     // the Grip zones window's row names
    switch (p) {
    case leftgrip::Part::SLIDE: return "part";
    case leftgrip::Part::SLIDE_LEFT: return "slide-left";
    case leftgrip::Part::MAG: return "mag";
    case leftgrip::Part::MAG_HC: return "mag-hc";
    case leftgrip::Part::GRIP: return "grip";
    default: return "";
    }
}
const char* spot_of_row(const std::string& row) {   // handpose.cpp's names for a hand in that zone, not holding
    if (row == "part") return "ready at slide";
    if (row == "slide-left") return "ready at slide from the left";
    if (row == "mag" || row == "mag-hc") return "ready at magazine";
    if (row == "grip") return "ready at front grip";
    return "";
}
void clear() { g_read_in = ""; g_live = g_wrote = false; g_move.clear(); g_spot.clear(); g_row.clear(); g_depth = g_frame = 0.0f; g_steps = 0; g_shift = {0, 0, 0}; g_turn = {0, 0, 0, 1}; g_dir = {0, 0, 0}; }
} // namespace

std::string row_of_move(const std::string& move) { return move.rfind(PREFIX, 0) == 0 ? move.substr(5) : std::string(); }

void pose() {
    clear();
    const auto& g = gun::now();
    if (!ready::now().hands_are_players || g.transform == nullptr || g.kind == nullptr) return;
    // the app's hand on an approach (HAND APPROACH): puppet.cpp places and shifts it; here only what the fingers ask
    std::string zone, move;
    float step = 0.0f;
    if (leftgrip::app_has_hand()) {
        if (!puppet::part_step(zone, move, step) || row_of_move(move) != zone) return;
        const auto v = puppet::track_view(move.c_str());
        if (!v.ok) return;
        g_row = zone; g_move = move; g_spot = spot_of_row(zone); g_steps = std::max(1, v.steps);
        g_frame = std::clamp(step, 0.0f, (float)g_steps); g_depth = g_frame / (float)g_steps;
        g_live = !g_spot.empty();
        g_read_in = "app";
        // 2026-12-17 (b262): what the keys shift the app's hand by at this frame (puppet.cpp applies it), and the side
        Vec3 kp{};
        Quat kq{0, 0, 0, 1};
        if (puppet::track_hand(move.c_str(), g_frame, kp, kq)) { g_shift = kp; g_turn = kq; g_wrote = true; }
        g_dir = puppet::near_dir();
        return;
    }
    // a real hand: in a zone, not holding it, nothing carried
    const leftgrip::Part in = leftgrip::hand_in();
    if (leftgrip::docked() != leftgrip::Part::NONE || reload::state_code() != 0) return;
    Vec3 centre{}, hand{};
    float r = 0.0f, shape_depth = 0.0f;
    // 2027-01-01 (RE8-369 / RE8-370, zonenear.h): a row with a grip animation zone (or with nodes) is read in that SHAPE, and a hand in
    // an animation zone is on its way before it is in any grip zone. A row with neither: the sum below, as it always was.
    const std::string shaped = leftgrip::real_work_hand(hand) ? zonenear::coming(row_of(in), hand, shape_depth, g_read_in) : std::string();
    if (!shaped.empty()) g_row = shaped;
    else {
        if (in == leftgrip::Part::NONE) return;
        g_row = row_of(in);
        if (g_row.empty() || !leftgrip::zone_place(g_row, centre, r) || r <= 0.001f || !leftgrip::real_work_hand(hand)) return;
        g_read_in = "ball";
    }
    g_move = PREFIX + g_row;
    const auto v = puppet::track_view(g_move.c_str());
    if (!v.ok) { g_move.clear(); return; }               // no move for this row: nothing is done
    g_steps = std::max(1, v.steps);
    g_depth = !shaped.empty() ? std::clamp(shape_depth, 0.0f, 1.0f) : std::clamp(1.0f - length(hand - centre) / r, 0.0f, 1.0f);
    g_frame = g_depth * (float)g_steps;
    g_spot = spot_of_row(g_row);
    g_live = !g_spot.empty();
    // the keys' shift of the drawn hand, in the gun's own axes
    Vec3 key_pos{};
    Quat key_rot{0, 0, 0, 1};
    if (!puppet::track_hand(g_move.c_str(), g_frame, key_pos, key_rot)) return;
    const bool turned = std::fabs(key_rot.x) > MIN_TURN || std::fabs(key_rot.y) > MIN_TURN || std::fabs(key_rot.z) > MIN_TURN;
    const float amount = length(key_pos);
    if ((amount < MIN_SHIFT_M && !turned) || amount > MAX_SHIFT_M) return;
    Vec3 gp{}, tp{};
    Quat gq{}, tq{};
    if (!tf_position().value(g.transform, &gp, sizeof gp) || !tf_rotation().value(g.transform, &gq, sizeof gq) || !std::isfinite(gq.w)) return;
    gq = qnorm(gq);
    if (!leftgrip::ik_target_work(tp, tq)) return;
    const Vec3 dp = rotate(gq, sides::fit(key_pos));
    const Quat dq = qnorm(qmul(qmul(gq, sides::fit(key_rot)), conjugate(gq)));
    // MOVED NOW, not asked: the hand wall reads this target after us and pushes on top of it (approach.h)
    g_wrote = jointwriter::move_hand_target_now(leftgrip::ik_work(), tp + dp, qnorm(qmul(dq, tq)));
    g_shift = key_pos;
    g_turn = key_rot;
    if (g_row != g_said_row && g_lines++ < MAX_LINES) {
        g_said_row = g_row;
        LOGI("%s approach: the work hand is in the %s zone with a move for it (%s, %d steps): depth %.2f, the drawn hand shifted %.1f mm%s", TAG,
             g_row.c_str(), g_move.c_str(), g_steps, g_depth, amount * 1000.0f, g_wrote ? "" : " (NOT written: the hand's target could not be moved)");
    }
}

bool live_move(std::string& move, std::string& spot, float& frame, int& steps) {
    if (!g_live) return false;
    move = g_move; spot = g_spot; frame = g_frame; steps = g_steps;
    return true;
}

std::string state_json() {
    char text[440];
    std::snprintf(text, sizeof text, ",\"near\":{\"row\":\"%s\",\"move\":\"%s\",\"depth\":%.3f,\"frame\":%.2f,\"wrote\":%s,\"shift\":[%.4f,%.4f,%.4f],"
                  "\"turn_q\":[%.4f,%.4f,%.4f,%.4f],\"dir\":[%.3f,%.3f,%.3f],\"in\":\"%s\"}",
                  g_row.c_str(), g_move.c_str(), g_depth, g_frame, g_wrote ? "true" : "false", g_shift.x, g_shift.y, g_shift.z,
                  g_turn.x, g_turn.y, g_turn.z, g_turn.w, g_dir.x, g_dir.y, g_dir.z, g_read_in);
    return text;
}

} // namespace vr8::approach
