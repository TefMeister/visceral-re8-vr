// reload.cpp -- see reload.h
#define _CRT_SECURE_NO_WARNINGS   // the learned-hold file uses a plain C file call (as leftgrip.cpp does)
#include "reload.h"

#include "reloadstate.h"   // the state and the small helpers (split off 2026-12-29)
#include "shells.h"

namespace vr8::reload {

using namespace own;

bool in_pouch() { return g_in_pouch && managed(); }
bool pouch_spot(Vec3& room, float& radius_m) { radius_m = g_pouch[3]; return pouch_room(room); }
bool mag_seated() { return g_st == St::SEATED || !managed(); }

bool mag_hand_target(const Vec3& off, Vec3& p, Quat& q) {
    Pose gun_pose{};
    if (!managed() || !g_rest_ok || !gun_world(gun_pose)) return false;
    Pose m = mul(gun_pose, g_seat);
    m.p = m.p + rotate(gun_pose.q, off);
    const Pose joint = mul(m, inverse(hold()));
    const Pose t = g_t2j_ok ? mul(joint, inverse(g_t2j)) : joint;
    p = t.p;
    q = t.q;
    return finite(t);
}
void puppet_take() {
    if (!managed() || !g_rest_ok || g_st != St::SEATED) { say("the app's move: the magazine is not seated in a gun reloaded by hand: nothing taken"); return; }
    take_rounds_out();
    g_same = true;
    g_armed = false;
    g_pull_ok = false;
    g_puppet = true;
    leftgrip::release("the app's move takes the magazine");
    set_state(St::IN_HAND, "the app's move: the magazine is in the puppet hand");
}
void puppet_seat(const char* why) {
    if (!g_puppet) return;
    g_puppet = false;
    if (g_st != St::IN_HAND && g_st != St::PULLED) return;
    seat_rounds(false, g_mag_rounds);
    g_mag_rounds = 0;
    g_restore = RESTORE_FRAMES;
    set_state(St::SEATED, why);
}
bool well(Vec3& centre_world, float& radius_m) {
    if (!managed() || !g_well_ok) return false;
    centre_world = g_well_c;
    radius_m = g_well_r;
    return true;
}
const char* draw_word() { return g_draw; }
float well_dist() { return managed() ? g_well_dist : -1.0f; }
float path_step() { return managed() && (g_st == St::GUIDED || g_st == St::FINISH) ? g_s : -1.0f; }
int state_code() { return (managed() ? (int)g_st : 0) + (g_extra == Extra::SPARE ? 10 : g_extra == Extra::OLD ? 20 : 0); }

namespace {
// the guided way in (2026-12-06): where a magazine is on the path, and the ways in and home
Vec3 off_of(const Pose& gun_pose, const Pose& seat, const Pose& m) { return rotate(conjugate(gun_pose.q), m.p - seat.p); }
void home() { seat_rounds(!g_same, g_mag_rounds); g_mag_rounds = 0; g_restore = RESTORE_FRAMES; g_left_out.erase(g_gun_id); }
// 2026-12-29 (RE8-353, Tefa: "left hand should follow the mag that goes into the gun and get docked on it"): the magazine is home. With LG
// held the hand stays on it (leftgrip.h dock_on_mag); let go, it glides back to the controller
void stay_or_return(const Pose& seat, bool stay, float now) {
    if (stay) { leftgrip::dock_on_mag(); return; }
    g_held = mul(seat, inverse(hold()));
    g_return_t0 = now;
}
int look_rounds() { return g_same ? g_mag_rounds : std::max(1, ammo::capacity()); }   // RE8-225: a fresh one is full; its rounds are only counted once it is home
// the magazine that was in the gun or the hand drops from there; its rounds go back to the carried ammo
void drop_mag(const Pose& from, const char* why) { g_fall_from = from; g_fall_v = floormag::throw_speed(); g_fall_rounds = look_rounds(); bank(g_mag_rounds); g_mag_rounds = 0; set_state(St::FALLING, why); }
// a magazine in the hand at the well: on its path when the track has a finish mark (not for the app's own move), else in
void go_in(const Pose& gun_pose, const Pose& seat, const Pose& in_hand, const char* why) {
    const auto v = puppet::track_view(GUIDE_MOVE);
    if (!g_puppet && v.ok && v.finish > 0.0f) {
        float d = 0.0f;
        Vec3 c{};
        g_s = way_nearest(off_of(gun_pose, seat, in_hand), d);
        g_guide_off0 = way_point(g_s);   // the push starts where it sits on the path, not in the palm
        g_guide_c0 = leftgrip::real_work_hand(c) ? rotate(conjugate(gun_pose.q), c - gun_pose.p) : Vec3{0, 0, 0};
        set_state(St::GUIDED, "at the well: on its tuned path, pushed by the hand up to the finish mark");
        return;
    }
    g_insert_from = rel(gun_pose, in_hand);
    g_auto = false;
    set_state(St::INSERT, why);
}
} // namespace
int rounds_out() { return !managed() || g_st == St::SEATED || g_st == St::NOMAG ? -1 : g_st == St::FALLING ? g_fall_rounds : look_rounds(); }

void frame() {
    reloadhook::place();
    const auto& player = ready::now();
    const auto& g = gun::now();
    const float now = now_s();
    if (player.generation != g_player_generation) {
        g_player_generation = player.generation; g_whand = nullptr;
        // 2026-12-23: the plugin outlives a load (rack.cpp has the same rule): rounds of dropped magazines and "this gun was
        // put away without its magazine" belong to the player they happened to. After a load the save's own gun came back
        // with no magazine in it, and the next fresh one got 3 rounds that save never had [verified-live, simulator, n=1].
        if (!g_kept.empty() || g_mag_rounds != 0 || g_extra_rounds != 0 || !g_left_out.empty())
            LOGI("%s reload: a new player (a load): %d round(s) out of the gun and %d missing magazine(s) of the old one are let go", TAG, g_mag_rounds + g_extra_rounds, (int)g_left_out.size());
        g_kept.clear();
        g_mag_rounds = g_extra_rounds = 0;
        g_left_out.clear();
        g_st = St::SEATED;       // or new_gun() below counts the old gun's magazine again
        g_extra = Extra::NONE;
    }
    if (g.generation != g_gun_generation) new_gun();
    const bool ours = managed();
    reloadhook::block(g.kind != nullptr && ((g.kind->reload == gun::Reload::MAG && g.magazine != nullptr) || breech::works() || shells::by_hand_only()) && bridge::live() && bridge::flag(bridge::S_ACTIVE));
    const unsigned blocked = reloadhook::blocked();
    if (blocked != 0 && g_blocked_told == 0) say("the game's own reload was skipped for the first time");
    g_blocked_told = blocked;
    const bool lg = leftgrip::grip_held(), b = bridge::flag(bridge::S_R_B);   // 2026-12-05: the app's grip while puppet is on
    const magrelease::Asked mag_ask = magrelease::rule().step(g.kind == nullptr || g.kind->shape == gun::Shape::PISTOL, bbutton::managing() ? bbutton::tapped() : b && !g_b_was, bridge::flag(sides::work_hand().trigger), leftgrip::docked() == leftgrip::Part::MAG || leftgrip::docked() == leftgrip::Part::MAG_HC, lg, switches::off("ltrelease"), sides::flipped(), leftgrip::docked() != leftgrip::Part::NONE);
    const bool lg_pressed = lg && !g_lg_was, b_pressed = mag_ask.release;   // 2026-12-26 (RE8-286, magrelease.h): a long gun's magazine goes by the LEFT TRIGGER with the left hand on it; B (its tap, bbutton.h) only on pistols
    g_lg_was = lg;
    g_b_was = b;
    if (!ours) return;
    if (g_bullet == 0) g_bullet = ammo::bullet();   // not known yet when the gun came
    read_file(now);
    pool::want_mag_copy();
    if (const auto& w = sides::work_hand(); g_whand == nullptr || g_whand_side != w.hand) { if (g_whand_side >= 0 && g_whand_side != w.hand) g_t2j_ok = false; g_whand = jointwriter::joint_by_name(player.transform, w.wrist); g_whand_side = w.hand; }
    Pose gun_pose{}, hand{};
    if (!gun_world(gun_pose)) return;
    const bool have_hand = hand_world(hand);
    if (have_hand) measure_target(hand);
    if (!g_rest_ok && g_st == St::SEATED) capture_rest(gun_pose);
    if (!g_rest_ok) {
        // a gun that came back without its magazine: its seat is not known until one has sat in it; the first seat
        // then is taken at the magazine joint as the game holds it now
        Pose world{};
        if (g_st == St::NOMAG && joint_local(g.magazine, g_rest_local) && joint_world(g.magazine, world)) { g_seat = rel(gun_pose, world); g_rest_ok = true; g_have_j2 = false; }
        else return;
    }
    track_pouch();
    const Pose seat = mul(gun_pose, g_seat);
    const leftgrip::Part docked = leftgrip::docked();
    const bool on_mag = docked == leftgrip::Part::MAG || docked == leftgrip::Part::MAG_HC;

    // the hand's hold of the magazine: measured while the hand sits docked under the seated magazine (the joints as
    // they were DRAWN last frame are still standing at this point of the frame)
    if (g_st == St::SEATED && on_mag && lg && have_hand && leftgrip::mag_hold_counts()) {   // RE8-353: not while it is drawn as the two-handed grip
        Pose mag{};
        if (joint_world(g.magazine, mag)) {
            const Pose h = rel(hand, mag);
            if (finite(h) && length(h.p) < 0.25f) {
                const bool first = !g_hold_ok;
                g_hold = fit_hold(h);   // kept as for a gun in the right hand (sides.h)
                g_hold_ok = true;
                if (first) { save_hold(g_gun_id, g_hold); say("the hand's hold of this gun's magazine is kept now (%.3f %.3f %.3f from the hand joint)", h.p.x, h.p.y, h.p.z); }
            }
        }
    }
    Pose pulled{};
    const bool have_pulled = g_st == St::PULLED && pulled_hand(gun_pose, pulled);
    magtune::fade(have_pulled ? dist(mul(pulled, fit_hold(base_hold())).p, seat.p) / std::max(0.01f, g_pull_m) : 1.0f);   // the seat wins at the seat
    const Pose in_hand = have_pulled ? mul(pulled, hold()) : have_hand ? mul(hand, hold()) : seat;   // where a magazine in the hand is
    place_well(gun_pose, seat);
    const float d_seat = dist(in_hand.p, seat.p);                    // how far a released magazine has been pulled
    const float d_well = dist(in_hand.p, g_well_c);                  // how far a magazine in the hand is from the well's middle
    const bool in_well = d_well < g_well_r;
    g_well_dist = (g_st == St::IN_HAND || g_st == St::PULLED || (g_st == St::NOMAG && g_extra == Extra::OLD)) && have_hand ? d_well : -1.0f;
    const bool can_grab = (lg_pressed || (lg && g_pouch_entered)) && g_in_pouch && docked == leftgrip::Part::NONE;
    if (lg_pressed && !g_in_pouch && g_pouch_d >= 0.0f && g_pouch_d < g_pouch[3] * 3.0f)   // a near miss: say how near
        say("LG pressed near the pouch but not in it: %.0f cm from its middle, it is %.0f cm big", g_pouch_d * 100.0f, g_pouch[3] * 100.0f);
    if (lg_pressed && *g_pouch_why != 0) {
        static int told = 0;
        if (told++ < 5) say(leftgrip::app_has_hand() ? "LG pressed: the pouch cannot be reached now: the app holds the left hand (HAND ON or a move)"
                          : bridge::flag(sides::work_hand().asleep) ? "LG pressed: the pouch cannot be reached now: that hand's controller is asleep"
                          : "LG pressed: the pouch cannot be reached now: the headset could not be read");
    }
    if (can_grab) say(lg_pressed ? "the pouch: LG pressed in it (state %.0f, extra %.0f)" : "the pouch: the hand came in with LG held (state %.0f, extra %.0f)", (float)(int)g_st, (float)(int)g_extra);

    switch (g_st) {
    case St::SEATED:
        if (b_pressed && now >= g_dwell_until) {
            if (!mag_ask.by_trigger) bbutton::flick();   // Tefa 2026-12-22: "right thumb has to do a little flick when let go" (B's tap, bbutton.h)
            take_rounds_out();
            g_same = true;
            g_armed = false;
            if (on_mag && lg) {
                Vec3 c{};
                g_pull_ok = have_hand && leftgrip::real_work_hand(c);
                if (g_pull_ok) {
                    g_pull_hand0 = g_ease_from = rel(gun_pose, hand);
                    g_pull_c0 = rotate(conjugate(gun_pose.q), c - gun_pose.p);
                    if (!leftgrip::mag_hold_counts()) { g_pull_hand0 = mul(g_seat, inverse(fit_hold(base_hold()))); g_ease_t0 = now; }   // RE8-353: the pull is the magazine's; the hand glides onto it
                }
                else say("B with the hand docked, but the hand or the controller could not be read: the hand goes to the controller");
                leftgrip::release("B: the magazine comes out onto the hand");
                set_state(St::PULLED, g_extra == Extra::SPARE ? "B with the hand docked and a spare in it" : "B with the hand docked under it");
            } else {
                drop_mag(seat, "B with no hand under it: it drops"); g_fall_v = Vec3{0, 0, 0};   // out of the gun, not out of a hand: no throw
            }
            break;
        }
        if (can_grab && g_extra == Extra::NONE && !sides::flipped()) {   // (Tefa 2026-12-30, the spare: "no 2 mags in hand for it")
            const int carried = ammo::carried();
            if (carried == 0 && kept() == 0) say("LG at the pouch: no rounds carried, no spare");
            else if (!pool::mag_copy_ready()) say("LG at the pouch: the second magazine is not made yet (the pool is still at it): try again in a moment");
            else { g_extra = Extra::SPARE; g_extra_rounds = 0; say("LG at the pouch: a SPARE magazine in the left hand, the gun's still seated (carried %.0f)", (float)carried); }
        }
        // the hand with the spare comes to the gun's magazine: it docks under it without a fresh press
        if (g_extra == Extra::SPARE && lg && docked == leftgrip::Part::NONE) {
            const leftgrip::Part in = leftgrip::hand_in();
            if (in == leftgrip::Part::MAG || in == leftgrip::Part::MAG_HC) leftgrip::take_now();
        }
        break;
    case St::PULLED:
        if (!lg) {
            if (d_seat < g_pull_m) {
                seat_rounds(false, g_mag_rounds);
                g_mag_rounds = 0;
                g_restore = RESTORE_FRAMES;
                set_state(St::SEATED, "let go before it was out: it is back in");
            } else {
                drop_mag(in_hand, "let go: it drops");
            }
        } else if (d_seat > g_pull_m) {
            if (g_extra == Extra::SPARE) {
                // THE SWAP: the spare goes in by itself, the one that came out stays in the palm
                g_insert_from = rel(gun_pose, mul(in_hand, spare_off()));
                g_extra = Extra::OLD;
                g_extra_rounds = g_mag_rounds;
                g_mag_rounds = 0;
                g_same = false;
                g_auto = true;
                set_state(St::INSERT, "pulled out with a spare in the hand: the spare goes in by itself, the old one stays in the palm");
            } else {
                if (have_pulled) { g_ease_from = rel(gun_pose, pulled); g_ease_t0 = now; }
                set_state(St::IN_HAND, "pulled out");
            }
        }
        break;
    case St::IN_HAND:
        if (!g_puppet && !g_armed && !gliding(now) && d_well > g_well_r + ARM_EXTRA_M) g_armed = true;   // a move on the slider is its own way in
        if (!lg) {
            drop_mag(in_hand, "left grip let go: it drops");
        } else if (g_armed && in_well) {
            go_in(gun_pose, seat, in_hand, "at the well: it goes in");
        }
        break;
    case St::FALLING:
        if (now - g_t0 > FALL_S) set_state(St::NOMAG, "it is gone");
        [[fallthrough]];
    case St::NOMAG:
        if (g_extra == Extra::SPARE) {   // 2026-12-24 (RE8-253): B away from the gun with a spare in the hand: once the old one is gone the spare IS the magazine in the hand
            if (!lg || g_st != St::NOMAG) break;
            g_extra = Extra::NONE;
            g_same = false;
            g_armed = true;
            g_mag_rounds = 0;
            set_state(St::IN_HAND, "the gun has none now: the spare in the hand is its next magazine");
        } else if (can_grab) {
            if (g_extra == Extra::OLD) break;                        // the old one is in that hand: it goes in at the well (below)
            const int carried = ammo::carried();
            if (carried == 0 && kept() == 0) { say("LG at the pouch: no rounds carried, no magazine"); break; }
            g_same = false;
            g_armed = true;
            g_mag_rounds = 0;
            set_state(St::IN_HAND, "LG at the pouch: a fresh magazine in the left hand");
        } else if (g_extra == Extra::OLD && lg && in_well) {
            // the gun has none and the old one is in the palm: it goes back in with its own rounds
            g_mag_rounds = g_extra_rounds;
            g_extra = Extra::NONE;
            g_extra_rounds = 0;
            g_same = true;
            go_in(gun_pose, seat, in_hand, "the old magazine at the well of a gun with none: it goes in");
        }
        break;
    case St::INSERT:
        if (now - g_t0 >= INSERT_S) {
            home();
            const bool rode = !g_auto && !g_puppet && g_extra == Extra::NONE && !switches::off("magfollow");
            if (g_auto) g_dwell_until = now + DWELL_S;
            g_auto = false;
            set_state(St::SEATED, "it is home");
            if (rode) stay_or_return(seat, lg, now);
        }
        break;
    case St::GUIDED: {
        float d = 0.0f;
        Vec3 c{};
        const Vec3 off_h = leftgrip::real_work_hand(c) ? g_guide_off0 + (rotate(conjugate(gun_pose.q), c - gun_pose.p) - g_guide_c0) : off_of(gun_pose, seat, in_hand);
        const float s_h = way_nearest(off_h, d);
        const auto v = puppet::track_view(GUIDE_MOVE);
        if (!lg) {   // before the finish mark: it drops (Tefa's "a")
            drop_mag(on_path(gun_pose, seat, g_s), "left grip let go before the finish mark: it drops");
        } else if (!v.ok || v.finish <= 0.0f) {
            go_in(gun_pose, seat, on_path(gun_pose, seat, g_s), "the path or its finish mark went away: it goes in");
        } else {
            g_s += (s_h - g_s) * GUIDE_EASE;
            if (g_s >= v.finish) { g_s0 = g_s; set_state(St::FINISH, "past the finish mark: the game pushes it home"); }
            else if (s_h <= 0.01f && d > GUIDE_LEAVE_M) { g_armed = false; set_state(St::IN_HAND, "pulled back out of the well"); }
        }
        break;
    }
    case St::FINISH: {   // whatever the hand does now: the game takes it home along the rest of the path
        const auto v = puppet::track_view(GUIDE_MOVE);
        g_s = g_s0 + (now - g_t0) * FINISH_SPS;
        if (!v.ok || g_s >= (float)v.steps) {
            home();
            set_state(St::SEATED, "it is home, finished by the game");
            stay_or_return(seat, lg && g_extra == Extra::NONE && !switches::off("magfollow"), now);
        }
        break;
    }
    }
    if (g_extra != Extra::NONE && !lg && g_st != St::INSERT && g_st != St::FINISH) drop_extra(hand, have_hand);
}


} // namespace vr8::reload
