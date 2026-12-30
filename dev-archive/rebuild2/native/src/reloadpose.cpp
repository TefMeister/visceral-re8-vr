// reloadpose.cpp -- see reload.h: pose(), split off reload.cpp 2026-12-29 (F-703 / RE8-342, move-only)
#define _CRT_SECURE_NO_WARNINGS   // reloadstate.h: the learned-hold file uses a plain C file call
#include "reloadstate.h"
#include "spare.h"
#include "sparerule.h"

namespace vr8::reload {

using namespace own;

// 2026-12-30 (RE8-273): the spare in the left hand while the right one holds a gun is not the gun worked on here: put aside with its magazine
// out, it must stay without one (the game would draw it back in)
static void spare_without_magazine() {
    const auto& s = spare::now();
    const int i = spare::beside() ? sparerule::index_of(s.item) : -1;
    if (i < 0 || g_left_out.count(std::string(sparerule::PISTOLS[i].number) + "_Inventory") == 0) return;
    static unsigned generation = ~0u;
    static MO* magazine[2]{};
    if (s.generation != generation) {
        generation = s.generation;
        magazine[0] = jointwriter::joint_by_name(s.transform, L"Magazine");
        magazine[1] = jointwriter::joint_by_name(s.transform, L"Magazine_second");
    }
    for (MO* joint : magazine) if (joint != nullptr) jointwriter::ask_joint_scale(jointwriter::Owner::Reload, joint, Vec3{GONE_SCALE, GONE_SCALE, GONE_SCALE});
}

void pose() {
    spare_without_magazine();
    g_draw = !managed() ? "not a magazine gun now" : !g_rest_ok ? "the seat is not known" : "no gun place";
    if (!managed() || !g_rest_ok) return;
    using jointwriter::Owner;
    const auto& g = gun::now();
    const float now = now_s();
    Pose gun_pose{}, hand{};
    if (!gun_world(gun_pose)) return;
    g_draw = "yes";
    bool have_hand = hand_world(hand);             // the hand as praydog's layer placed it this frame
    if (have_hand) hand.p = hand.p + armstretch::shift(!sides::work_hand().right(), hand.p);   // ... and as the rubber arm will draw it
    // 2026-12-05 (puppet.h): the app's hand is drawn where the puppet's ask puts it at the flush, as a docked one is. Read BEFORE the glides since
    // 2026-12-29 (F-766): a glide that headed for the controller while the app held the hand threw the magazine 34 cm aside, and back into the well
    Pose pup{};
    if (leftgrip::app_has_hand() && puppet::left_target(pup.p, pup.q)) { hand = g_t2j_ok ? mul(pup, g_t2j) : pup; have_hand = true; }
    const Pose ctl = hand;                         // (the controller's: the glide back after a finished way in ends there)
    const bool have_ctl = have_hand;
    const Pose seat = mul(gun_pose, g_seat);
    auto write = [&](const Pose& m) {
        jointwriter::ask_joint_world(Owner::Reload, g.magazine, m.p, m.q);
        jointwriter::ask_joint_scale(Owner::Reload, g.magazine, Vec3{1, 1, 1});
        if (g_have_j2) {
            const Pose m2 = mul(m, g_j2_rel);
            jointwriter::ask_joint_world(Owner::Reload, g.magazine2, m2.p, m2.q);
            jointwriter::ask_joint_scale(Owner::Reload, g.magazine2, Vec3{1, 1, 1});
        }
    };
    Pose pulled{};
    const bool have_pulled = g_st == St::PULLED && pulled_hand(gun_pose, pulled);
    if (have_pulled) {
        hand = pulled;
        const float k = eased(now);   // RE8-353: the drawn hand glides onto the magazine; the magazine goes by `pulled` from the first frame
        Pose from = g_ease_from;
        if (k < 1.0f) from.p = from.p + (rel(gun_pose, pulled).p - g_pull_hand0.p);
        ask_hand(k < 1.0f ? mix(mul(gun_pose, from), pulled, k) : pulled);
    } else if (g_st == St::IN_HAND && have_hand && g_ease_t0 >= 0.0f) {   // just pulled out: from the pulled place to the controller, the magazine with it
        const float k = eased(now);
        if (k < 1.0f) { hand = mix(mul(gun_pose, g_ease_from), hand, k); ask_hand(hand); }
    }
    // DOCKED, NOT YET B: the hand is drawn where the dock holds it, not at the controller (the dock's ask lands at the
    // flush, after this is read), so what the palm carries goes by the dock's target (Tefa 2026-12-02 23:5x, b204:
    // "when my left hand docks on mag1, then the hand stays docked but the mag follows motion controller")
    Pose dock{};
    const bool have_dock = !have_pulled && leftgrip::dock_target(dock.p, dock.q);
    if (have_dock) hand = g_t2j_ok ? mul(dock, g_t2j) : dock;
    Pose palm = have_hand || have_pulled || have_dock ? mul(hand, hold()) : seat;   // the first place in the palm
    bool gun_mag_in_palm = false;
    switch (g_st) {
    case St::SEATED:
        if (g_restore > 0) {
            --g_restore;
            jointwriter::ask_joint_local(Owner::Reload, g.magazine, g_rest_local.p, g_rest_local.q);
            jointwriter::ask_joint_scale(Owner::Reload, g.magazine, Vec3{1, 1, 1});
            if (g_have_j2) {
                jointwriter::ask_joint_local(Owner::Reload, g.magazine2, g_rest2_local.p, g_rest2_local.q);
                jointwriter::ask_joint_scale(Owner::Reload, g.magazine2, Vec3{1, 1, 1});
            }
        }
        if (g_return_t0 >= 0.0f) {   // home after the game finished it: the hand glides back to the controller
            float k = (now - g_return_t0) / RETURN_S;
            if (k >= 1.0f || !have_ctl) g_return_t0 = -1.0f;
            else { k = k * k * (3.0f - 2.0f * k); ask_hand(mix(g_held, ctl, k)); }
        }
        // after the spare went in by itself the hand stays under it for a moment
        if (now < g_dwell_until) {
            palm = mul(seat, inverse(spare_off()));   // as at the end of its way in: the new one in the second place
            ask_hand(mul(palm, inverse(hold())));
        }
        break;
    case St::PULLED:
    case St::IN_HAND:
        if (have_hand || have_pulled) { write(palm); gun_mag_in_palm = true; }
        break;
    case St::FALLING: {
        const float t = now - g_t0;
        Pose m = g_fall_from;
        m.p = m.p + scaled(g_fall_v, t) + Vec3{0, -0.5f * GRAVITY * t * t, 0};
        if (t <= FALL_S && floormag::reached(m.p)) { floormag::land(m.p, m.q, g_fall_rounds); g_t0 = now - FALL_S - 1.0f; }   // 2026-12-22: it lies there; this one is gone
        write(m);
        break;
    }
    case St::NOMAG:
        jointwriter::ask_joint_scale(Owner::Reload, g.magazine, Vec3{GONE_SCALE, GONE_SCALE, GONE_SCALE});
        if (g_have_j2) jointwriter::ask_joint_scale(Owner::Reload, g.magazine2, Vec3{GONE_SCALE, GONE_SCALE, GONE_SCALE});
        break;
    case St::GUIDED:
    case St::FINISH: {   // on its path, the hand held on it (and still held while the game finishes it)
        const Pose m = on_path(gun_pose, seat, g_s);
        write(m);
        g_held = mul(m, inverse(hold()));
        ask_hand(g_held);
        palm = m;
        gun_mag_in_palm = true;
        break;
    }
    case St::INSERT: {
        float k = std::clamp((now - g_t0) / INSERT_S, 0.0f, 1.0f);
        k = k * k * (3.0f - 2.0f * k);
        const Pose m = mix(mul(gun_pose, g_insert_from), seat, k);
        write(m);
        if (g_auto) {
            // the hand carries it up: where the hand would be with this magazine in its second place
            ask_hand(mul(mul(m, inverse(spare_off())), inverse(hold())));
            palm = mul(m, inverse(spare_off()));
        } else if (!g_puppet && g_extra == Extra::NONE && !switches::off("magfollow")) {
            ask_hand(mul(m, inverse(hold())));   // RE8-353: the hand goes in with the magazine it carries
        }
        break;
    }
    }
    // the other magazine in the palm (the pool's second magazine)
    if (g_extra == Extra::SPARE) {
        const Pose s = mul(palm, spare_off());
        const int cap = ammo::capacity();
        pool::mag_copy(s.p, s.q, cap > 0 ? cap : 1);
    } else if (g_extra == Extra::OLD) {
        const Pose s = gun_mag_in_palm ? mul(palm, spare_off()) : palm;
        pool::mag_copy(s.p, s.q, g_extra_rounds);
    } else if (g_extra_fall_t0 >= 0.0f) {
        const float t = now - g_extra_fall_t0;
        const Vec3 at = g_extra_fall.p + scaled(g_extra_fall_v, t) + Vec3{0, -0.5f * GRAVITY * t * t, 0};
        if (t > FALL_S) g_extra_fall_t0 = -1.0f;
        else if (floormag::reached(at)) { floormag::land(at, g_extra_fall.q, g_extra_fall_rounds); g_extra_fall_t0 = -1.0f; }
        else pool::mag_copy(at, g_extra_fall.q, g_extra_fall_rounds);
    }
    // the tuning spheres: the pouch and the well
    Vec3 spot{}, world{};
    if (leftgrip::sphere_wanted("pouch") && pouch_room(spot) && leftgrip::room_to_world(spot, world)) pool::ball(pool::POUCH, world, g_pouch[3], pool::Colour::HOLSTER);
    place_well(gun_pose, seat);
    if (leftgrip::sphere_wanted("well")) pool::ball(pool::ball_slot(pool::WELL, leftgrip::hand_inside(g_well_c, g_well_r)), g_well_c, g_well_r, pool::Colour::WELL);
}

} // namespace vr8::reload
