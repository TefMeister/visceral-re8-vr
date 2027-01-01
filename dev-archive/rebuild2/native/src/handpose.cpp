// handpose.cpp -- see handpose.h
#include "handpose.h"

#include <windows.h>

#include <cctype>
#include <filesystem>
#include <map>
#include <vector>

#include "approach.h"
#include "breech.h"
#include "bridge.h"
#include "gun.h"
#include "json_mini.h"
#include "jointwriter.h"
#include "leftgrip.h"
#include "medhand.h"
#include "partmove.h"
#include "pullread.h"
#include "puppet.h"
#include "ready.h"
#include "gateload.h"
#include "reload.h"
#include "shells.h"
#include "sides.h"
#include "gunpick.h"
#include "spare.h"
#include "switches.h"

namespace vr8::handpose {

namespace {
// ---- the named numbers ------------------------------------------------------------------------------------------
constexpr float EASE_S = 0.12f;            // from one pose to the next (design note 2026-12-09, section 3)
constexpr float RECHECK_S = 0.05f;         // a pose file in use is looked at again this often (changed on disk = shown);
                                           // 0.5 until 2026-12-11, 0.2 until 2026-12-13 (Tefa: the sliders "do lag so if
                                           // they can be made more sharply move with the sliders that would be great")
constexpr float MISSING_RECHECK_S = 0.25f; // a file that was not there is looked for again this often (1.0 until 2026-12-14:
                                           // a key's pose file is made by the Hand poses tab's first touch and must show at once)
constexpr float TRIGGER_DOWN = 0.5f;       // the bridge's right trigger above this: "trigger pulled"
constexpr int FINGER_JOINTS = 15;          // per hand, the same list as fingers.cpp
constexpr float PI = 3.14159265358979f;
enum Hand : int { LEFT = 0, RIGHT = 1, HANDS = 2 };
const char* const HAND_NAME[HANDS] = {"left", "right"};

const char* const JOINT_NAMES[HANDS][FINGER_JOINTS] = {
    {"L_IndexF1", "L_IndexF2", "L_IndexF3", "L_MiddleF1", "L_MiddleF2", "L_MiddleF3", "L_RingF1", "L_RingF2",
     "L_RingF3", "L_PinkyF1", "L_PinkyF2", "L_PinkyF3", "L_Thumb1", "L_Thumb2", "L_Thumb3"},
    {"R_IndexF1", "R_IndexF2", "R_IndexF3", "R_MiddleF1", "R_MiddleF2", "R_MiddleF3", "R_RingF1", "R_RingF2",
     "R_RingF3", "R_PinkyF1", "R_PinkyF2", "R_PinkyF3", "R_Thumb1", "R_Thumb2", "R_Thumb3"},
};

// ---- pose files -------------------------------------------------------------------------------------------------
struct PoseFile {
    bool exists = false;
    std::filesystem::file_time_type stamp{};
    bool has[FINGER_JOINTS]{};      // per joint of the hand the file was read for
    Quat q[FINGER_JOINTS]{};
    int count = 0;                  // joints of that hand in it (0 = an empty file: counts as none, as Hand Poser's)
    float checked_at = -100.0f;
    unsigned version = 0;           // +1 each time it is read anew
};
std::map<std::string, PoseFile> g_files;   // key: "<hand>|<name>", "<hand>m|<name>" = read from the other hand's joints, mirrored

std::wstring guns_dir() {
    wchar_t exe[MAX_PATH]{};
    GetModuleFileNameW(nullptr, exe, MAX_PATH);
    std::wstring path(exe);
    path = path.substr(0, path.find_last_of(L"\\/") + 1);
    return path + L"reframework\\data\\hand_poser\\guns\\";
}

std::string safe_name(std::string s) {   // Hand Poser's SafeName: Windows' bad file-name characters become '_'
    for (char& c : s)
        if (c == '<' || c == '>' || c == ':' || c == '"' || c == '/' || c == '\\' || c == '|' || c == '?' || c == '*' ||
            (unsigned char)c < 32)
            c = '_';
    return s;
}

std::wstring widen(const std::string& s) {
    if (s.empty()) return L"";
    const int n = MultiByteToWideChar(CP_UTF8, 0, s.data(), (int)s.size(), nullptr, 0);
    std::wstring w(n, L'\0');
    MultiByteToWideChar(CP_UTF8, 0, s.data(), (int)s.size(), w.data(), n);
    return w;
}

bool same_name(const std::string& a, const char* b) {
    size_t i = 0;
    for (; i < a.size() && b[i] != 0; ++i)
        if (std::tolower((unsigned char)a[i]) != std::tolower((unsigned char)b[i])) return false;
    return i == a.size() && b[i] == 0;
}

void read_file(Hand side, const std::string& name, PoseFile& f, bool mirrored) {
    const int from = mirrored ? 1 - side : side;   // whose joints the file names
    const std::wstring path = guns_dir() + widen(safe_name(name)) + L".json";
    std::error_code ec;
    const bool exists = std::filesystem::exists(path, ec) && !ec;
    if (!exists) {
        if (f.exists) LOGI("%s handpose: '%s' is gone", TAG, name.c_str());
        f = PoseFile{};
        return;
    }
    const auto stamp = std::filesystem::last_write_time(path, ec);
    if (ec) return;
    if (f.exists && stamp == f.stamp) return;
    json::Value v;
    if (!json::load_file(path, v)) return;   // half written: keep what was read, try again next time
    const json::Value* joints = v.get("joints");
    PoseFile fresh;
    fresh.exists = true;
    fresh.stamp = stamp;
    fresh.version = f.version + 1;
    if (joints != nullptr && joints->kind == json::Value::OBJ) {
        for (const auto& [joint, angles] : joints->obj) {
            if (angles.kind != json::Value::ARR || angles.arr.size() < 3) continue;   // null = not held
            for (int i = 0; i < FINGER_JOINTS; ++i) {
                if (!same_name(joint, JOINT_NAMES[from][i])) continue;
                fresh.q[i] = euler_deg_to_quat((float)angles.arr[0].n, (float)angles.arr[1].n, (float)angles.arr[2].n);
                if (mirrored) fresh.q[i] = sides::mirrored_turn(fresh.q[i]);
                if (!fresh.has[i]) ++fresh.count;
                fresh.has[i] = true;
            }
        }
    }
    // (2026-12-11: the Hand poses tab rewrites a file up to 20 times a second while a slider is dragged: one line per 50 reads)
    if (fresh.version <= 1 || fresh.version % 50 == 0)
        LOGI("%s handpose: '%s' read (%d %s finger joints%s, read %u times)", TAG, name.c_str(), fresh.count, HAND_NAME[from], mirrored ? ", mirrored onto the other hand" : "", fresh.version);
    f = fresh;
}

// the file of that name for that hand, looked at again when due; nullptr = none, or none of that hand's joints in it.
// 2026-12-30 (RE8-273, RE8-274): every pose with a gun is kept for the gun in the RIGHT hand. With it in the left one each hand takes the
// other's joints, mirrored as holds are (sidestable.h): the skeleton's two hands are each other's exact mirror that way, 15 joint pairs
// 0.0 degrees and 0.0 mm apart [measured 2026-12-30, tools/sim/q_mirror_joints.lua]
bool g_mirrored = false;   // pose()'s word for the hand it is doing
const PoseFile* file_for(Hand side, const std::string& name) {
    const bool mirrored = g_mirrored;
    auto& f = g_files[std::string(side == LEFT ? "l" : "r") + (mirrored ? "m|" : "|") + name];
    const float now = now_s();
    if (now - f.checked_at >= (f.exists ? RECHECK_S : MISSING_RECHECK_S)) {
        f.checked_at = now;
        read_file(side, name, f, mirrored);
    }
    return (f.exists && f.count > 0) ? &f : nullptr;
}

// ---- which spot -------------------------------------------------------------------------------------------------
const char* area_name(leftgrip::Part p) {
    switch (p) {
    case leftgrip::Part::SLIDE: return "slide";
    case leftgrip::Part::SLIDE_LEFT: return "slide from the left";
    case leftgrip::Part::MAG:
    case leftgrip::Part::MAG_HC: return "magazine";
    case leftgrip::Part::GRIP: return "front grip";
    default: return "";
    }
}

// the left hand's spot and the chain of spots to try for it, most specific first
std::vector<std::string> left_chain(std::string& spot) {
    const int code = (!switches::off("reload") && !switches::off("leftgrip")) ? reload::state_code() : 0;
    const bool old_in_palm = code >= 20, spare = code >= 10 && code < 20;
    const int st = code % 10;
    const bool mag_in_hand = st == 2 || st == 6 || (st == 5 && !switches::off("magfollow"));   // in the hand / on its path, pushed by the hand / going in with the hand (RE8-353)
    const leftgrip::Part docked = leftgrip::docked();
    // 2026-12-26 (RE8-296): two shells still in the hand have their own spot; with no pose for it, the one-shell pose
    if (!switches::off("shells") && shells::count_in_hand() >= 2) { spot = "two shells in hand"; return {spot, "shell in hand", "magazine in hand"}; }
    if ((!switches::off("shells") && shells::in_hand()) || breech::round_in_hand()) { spot = "shell in hand"; return {spot, "magazine in hand"}; }   // 2026-12-19 (RE8-207)
    if (old_in_palm) { spot = "old magazine in palm, the new one going in"; return {spot, "two magazines in hand", "magazine in hand"}; }
    if (docked == leftgrip::Part::MAG || docked == leftgrip::Part::MAG_HC) {
        if (spare) { spot = "spare in hand, docked on the magazine"; return {spot, "magazine"}; }
        if (mag_in_hand) { spot = "magazine in hand"; return {spot}; }
        if (leftgrip::masked()) { spot = "front grip"; return {spot, "magazine"}; }   // RE8-353: it looks like the two-handed grip (one pose for both)
        spot = "magazine";
        return {spot};
    }
    if (docked != leftgrip::Part::NONE) { spot = area_name(docked); return {spot}; }
    if (spare) { spot = "spare in hand"; return {spot, "magazine in hand"}; }
    if (mag_in_hand) { spot = "magazine in hand"; return {spot}; }
    const leftgrip::Part in = leftgrip::hand_in();
    if (in != leftgrip::Part::NONE) { spot = std::string("ready at ") + area_name(in); return {spot, "ready"}; }
    // 2026-12-16 (RE8-150): two more spots. A spot with no pose file changes nothing (the hand is let go, as before).
    if (reload::in_pouch() || breech::in_pouch() || (!switches::off("shells") && shells::in_pouch())) { spot = "ready at pouch"; return {spot}; }   // the hand inside the ammo pouch's sphere, nothing held
    spot = "free";                                                         // a gun out, the left hand away from it
    return {spot};
}

// ---- the hands --------------------------------------------------------------------------------------------------
struct HandState {
    MO* joints[FINGER_JOINTS]{};
    bool joints_found = false;
    bool joints_missing_told = false;
    bool holding = false;
    std::string spot;               // where the hand is now ("" = nowhere this part knows)
    std::string file;               // the pose file in use ("" = none)
    std::string ease_key;           // what a change of eases from: the file, or inside a move (RE8-140) the move itself
    const void* file_b = nullptr;   // inside a move: the pose file above the frame, its version and the blend toward it
    unsigned version_b = 0;
    float k = 0.0f;
    std::string file_said;          // for the log: one line per change
    std::string spot_said;
    unsigned version = 0;           // the file's version the blend went to
    Quat out[FINGER_JOINTS]{};      // what was asked last frame (the blend starts from here)
    Quat from[FINGER_JOINTS]{};
    Quat to[FINGER_JOINTS]{};
    bool has_to[FINGER_JOINTS]{};
    float blend_start = -100.0f;
};
HandState g_hand[HANDS];
unsigned g_generation = 0;
unsigned g_gun_generation = 0;
const std::string EMPTY;

Quat slerp(Quat a, Quat b, float t) {
    float d = a.x * b.x + a.y * b.y + a.z * b.z + a.w * b.w;
    if (d < 0.0f) { b = {-b.x, -b.y, -b.z, -b.w}; d = -d; }
    float wa = 1.0f - t, wb = t;
    if (d < 0.9995f) {
        const float th = std::acos(d), s = std::sin(th);
        wa = std::sin((1.0f - t) * th) / s;
        wb = std::sin(t * th) / s;
    }
    Quat r{a.x * wa + b.x * wb, a.y * wa + b.y * wb, a.z * wa + b.z * wb, a.w * wa + b.w * wb};
    const float n = std::sqrt(r.x * r.x + r.y * r.y + r.z * r.z + r.w * r.w);
    if (n > 0.0f) { r.x /= n; r.y /= n; r.z /= n; r.w /= n; }
    return r;
}

bool find_joints(Hand side, MO* transform) {
    auto& hand = g_hand[side];
    if (hand.joints_found) return true;
    int missing = 0;
    for (int i = 0; i < FINGER_JOINTS; ++i) {
        hand.joints[i] = jointwriter::joint_by_name(transform, widen(JOINT_NAMES[side][i]).c_str());
        if (hand.joints[i] == nullptr) ++missing;
    }
    if (missing != 0) {
        if (!hand.joints_missing_told) {
            hand.joints_missing_told = true;
            LOGW("%s handpose: %d of %d %s finger joints were not found; that hand gets no pose", TAG, missing,
                 FINGER_JOINTS, HAND_NAME[side]);
        }
        return false;
    }
    return hand.joints_found = true;
}

void let_go(Hand side, const char* why) {
    auto& hand = g_hand[side];
    if (hand.holding) LOGI("%s handpose: %s hand let go (%s)", TAG, HAND_NAME[side], why);
    hand.holding = false;
    hand.file.clear();
    hand.version = 0;
}

void forget_everything() {
    for (auto& hand : g_hand) hand = HandState{};
}

// one hand: its spot, its file, the blend, the asks. `pull` (2026-12-31, RE8-210): how far the trigger is pulled when the chain is the
// pulled trigger's: the fingers stand that far between the gun's own pose and the pulled one; below 0 = whole poses, as everywhere else
void run_hand(Hand side, const std::string& gun, const std::vector<std::string>& chain, const std::string& spot,
              const std::string& own_file, MO* transform, float pull = -1.0f) {
    auto& hand = g_hand[side];
    hand.spot = spot;
    if (hand.spot != hand.spot_said) {
        hand.spot_said = hand.spot;
        LOGI("%s handpose: %s hand at '%s' (%s)", TAG, HAND_NAME[side], hand.spot.c_str(), gun.c_str());
    }
    // the file: "<gun> @ s", then "any gun @ s", along the chain; the right hand ends on the gun's own pose
    const PoseFile* f = nullptr;
    std::string name;
    for (const auto& s : chain) {
        name = gun + " @ " + s;
        if ((f = file_for(side, name)) != nullptr) break;
        name = "any gun @ " + s;
        if ((f = file_for(side, name)) != nullptr) break;
    }
    if (f == nullptr && !own_file.empty()) { name = own_file; f = file_for(side, name); }
    // 2026-12-14 (RE8-140, partmove.h): inside a move the fingers are keyed on HOW FAR THE PART IS PULLED: the pose
    // files of the keys either side of the frame, blended. The key at frame 0 is the spot's own file (found above); a
    // key at frame N has "<gun> @ <spot> @ N"; a key with no file keys the hand's place only.
    const PoseFile* fb = nullptr;
    float k = 0.0f;
    std::string ease_key = name;
    if (pull >= 0.0f && f != nullptr && !own_file.empty() && name != own_file) {
        if (const PoseFile* own = file_for(side, own_file)) { fb = f; f = own; k = pull; ease_key = "trigger of " + gun; name = own_file; }
    }
    if (side == sides::work_hand().hand && !spot.empty() && !switches::off("partmove")) {
        std::string move, move_spot;
        float frame = 0.0f;
        int steps = 0;
        // (2026-12-16, RE8-153: or the hand is coming into a zone: the move on how deep it is, approach.h)
        if ((partmove::live_move(move, move_spot, frame, steps) && move_spot == spot) ||
            (!switches::off("approach") && approach::live_move(move, move_spot, frame, steps) && move_spot == spot)) {
            std::vector<int> ats;
            puppet::track_keys(move.c_str(), ats);
            const PoseFile* lo = nullptr;
            const PoseFile* hi = nullptr;
            int lo_at = 0, hi_at = 0;
            std::string lo_name;
            auto consider = [&](int at, const PoseFile* pf, const std::string& pf_name) {
                if (pf == nullptr) return;
                if ((float)at <= frame) { lo = pf; lo_at = at; lo_name = pf_name; }
                if ((float)at >= frame && hi == nullptr) { hi = pf; hi_at = at; }
            };
            consider(0, f, name);
            for (int at : ats) {
                if (at <= 0) continue;
                const std::string key_name = gun + " @ " + spot + " @ " + std::to_string(at);
                consider(at, file_for(side, key_name), key_name);
            }
            if (lo == nullptr && hi != nullptr) { lo = hi; lo_at = hi_at; lo_name = gun + " @ " + spot + " @ " + std::to_string(hi_at); }
            if (lo != nullptr) {
                f = lo;
                name = lo_name;
                if (hi != nullptr && hi != lo && hi_at > lo_at) { fb = hi; k = (frame - (float)lo_at) / (float)(hi_at - lo_at); }
                ease_key = "move " + move + " of " + gun;
            }
        }
    }
    if (f == nullptr) {
        if (hand.file_said != "") { hand.file_said.clear(); LOGI("%s handpose: %s hand: no pose kept here", TAG, HAND_NAME[side]); }
        let_go(side, "no pose kept for this spot");
        return;
    }
    if (!find_joints(side, transform)) { let_go(side, "joints not found"); return; }
    if (name != hand.file_said) {
        hand.file_said = name;
        LOGI("%s handpose: %s hand takes '%s' (%d joints)", TAG, HAND_NAME[side], name.c_str(), f->count);
    }
    // a new target: blend from what is drawn now (what this part asked last frame, else the joint as the game left it)
    if (!hand.holding || name != hand.file || f->version != hand.version || fb != hand.file_b || k != hand.k ||
        (fb != nullptr && fb->version != hand.version_b) || ease_key != hand.ease_key) {
        // 2026-12-13: the SAME file read again (a slider moved on the Hand poses tab) is shown at once, no ease: the ease is
        // only for going from one pose to another (a new spot, a new gun). 2026-12-14: nor inside one move (the frame
        // moving from key to key IS the ease).
        const bool retuned = hand.holding && ease_key == hand.ease_key;
        for (int i = 0; i < FINGER_JOINTS; ++i) {
            Quat now_q{};
            if (hand.holding) now_q = hand.out[i];
            else if (!jointwriter::read_local_rotation(hand.joints[i], now_q)) now_q = f->q[i];
            const bool ha = f->has[i], hb = fb != nullptr && fb->has[i];
            hand.from[i] = now_q;
            hand.has_to[i] = ha || hb;
            hand.to[i] = ha && hb ? slerp(f->q[i], fb->q[i], k) : ha ? f->q[i] : hb ? fb->q[i] : now_q;
        }
        hand.blend_start = retuned ? now_s() - EASE_S : now_s();
        hand.file = name;
        hand.version = f->version;
        hand.file_b = fb;
        hand.version_b = fb != nullptr ? fb->version : 0;
        hand.k = k;
        hand.ease_key = ease_key;
        hand.holding = true;
    }
    float t = (now_s() - hand.blend_start) / EASE_S;
    if (t > 1.0f) t = 1.0f;
    if (t < 0.0f) t = 0.0f;
    t = t * t * (3.0f - 2.0f * t);
    for (int i = 0; i < FINGER_JOINTS; ++i) {
        if (!hand.has_to[i] && t >= 1.0f) {
            // a joint the pose does not name: let the game have it once the blend is over (no ask)
            hand.out[i] = hand.to[i];
            continue;
        }
        hand.out[i] = slerp(hand.from[i], hand.to[i], t);
        jointwriter::ask_local_rotation(jointwriter::Owner::HandPose, hand.joints[i], hand.out[i]);
    }
}
} // namespace

Quat euler_deg_to_quat(float x_deg, float y_deg, float z_deg) {
    // the engine's LocalEulerAngle order, MEASURED 2026-12-09 on five finger joints (get_LocalEulerAngle against
    // get_LocalRotation, the LEMI in hand): q = qy * qx * qz (|dot| >= 0.99998 for all five; the five other orders 0.82-0.97)
    auto axis = [](int i, float deg) {
        const float h = deg * PI / 360.0f, s = std::sin(h);
        return Quat{i == 0 ? s : 0.0f, i == 1 ? s : 0.0f, i == 2 ? s : 0.0f, std::cos(h)};
    };
    auto mul = [](Quat a, Quat b) {
        return Quat{a.w * b.x + a.x * b.w + a.y * b.z - a.z * b.y, a.w * b.y - a.x * b.z + a.y * b.w + a.z * b.x,
                    a.w * b.z + a.x * b.y - a.y * b.x + a.z * b.w, a.w * b.w - a.x * b.x - a.y * b.y - a.z * b.z};
    };
    return mul(mul(axis(1, y_deg), axis(0, x_deg)), axis(2, z_deg));
}

// 2026-12-11 (the Hand poses tab, RE8-113 V2): each finger joint's local angles as drawn, in degrees, x y z per joint in
// JOINT_NAMES order, for the app's state file; the tab starts a pose that has no file yet from these
std::string live_json(int side) {
    if (side < 0 || side >= HANDS) return "null";
    static Call euler("via.Joint", "get_LocalEulerAngle", 0);
    const auto& player = ready::now();
    if (player.transform == nullptr || !find_joints((Hand)side, player.transform)) return "null";
    std::string out = "[";
    char one[48];
    for (int i = 0; i < FINGER_JOINTS; ++i) {
        Vec3 e{};
        if (!euler.value(g_hand[side].joints[i], &e, sizeof e)) return "null";
        // 2026-12-14: the engine gives RADIANS [measured 2026-12-14, simulator: a pose file's 50 degrees read back as 0.87];
        // until b230 they went out as they came, so a pose started "from the fingers as drawn" started nearly flat
        std::snprintf(one, sizeof one, "%s%.2f,%.2f,%.2f", i ? "," : "", e.x * 180.0f / PI, e.y * 180.0f / PI, e.z * 180.0f / PI);
        out += one;
    }
    return out + "]";
}

bool holds(int side) { return side >= 0 && side < HANDS && g_hand[side].holding; }
const std::string& spot(int side) { return side >= 0 && side < HANDS ? g_hand[side].spot : EMPTY; }
// the holding hand's trigger: does the pulled pose have a say now, and how much of it (-1 = all of it: only yes / no is known)
struct Trigger { bool pressed = false, in = false; float amount = -1.0f; };
Trigger trigger_of(const sides::Side& side, const std::string& own_file) {
    Trigger t;
    t.pressed = t.in = bridge::read(side.trigger) > TRIGGER_DOWN;
    if (!pullread::live(side.hand) || file_for((Hand)side.hand, own_file) == nullptr) return t;   // nothing to stand between: as before
    t.amount = pullread::amount(side.hand);
    t.in = t.amount > 0.0f;
    return t;
}
// 2026-12-17 (the app's spot list, step D): where each hand REALLY is, before a shown spot takes over
std::string g_at[HANDS];
const std::string& spot_at(int side) { return side >= 0 && side < HANDS ? g_at[side] : EMPTY; }
const std::string& pose_file(int side) { return side >= 0 && side < HANDS ? g_hand[side].file : EMPTY; }

void pose() {
    const auto& player = ready::now();
    if (player.generation != g_generation) {
        g_generation = player.generation;
        forget_everything();
    }
    const auto& g = gun::now();
    if (g.generation != g_gun_generation) {   // another gun: every hand blends again from where it is
        g_gun_generation = g.generation;
        for (int s = 0; s < HANDS; ++s) g_hand[s].version = 0;
    }
    const char* stand_down = nullptr;
    if (player.transform == nullptr) stand_down = "no player";
    else if (!player.hands_are_players) stand_down = "a cutscene, a resting controller, or no bridge";
    else if (bridge::flag(bridge::S_GAME_ARMS)) stand_down = "the game's own arms";
    if (stand_down != nullptr) {
        for (int s = 0; s < HANDS; ++s) { let_go((Hand)s, stand_down); g_hand[s].spot.clear(); g_at[s].clear(); }
        return;
    }
    // 2026-12-16 (RE8-150): the app SHOWS a spot: that hand takes that spot's pose now, wherever it is (Enhanced VR
    // Presence's spot list; evp.json "show_spot"; gone with the app). Fingers only, as every pose here.
    std::string shown;
    // 2026-12-30 (RE8-273): the spare beside something in the right hand: the left hand holds it as the right one holds that pistol
    const bool beside = spare::beside();
    if (beside) {
        const std::string pistol = gunpick::name_of_item(spare::now().item);
        g_mirrored = true;
        const Trigger pull = trigger_of(sides::LEFT, pistol);
        g_at[LEFT] = pull.pressed ? "trigger pulled" : "";
        run_hand(LEFT, pistol, pull.in ? std::vector<std::string>{"trigger pulled"} : std::vector<std::string>{}, g_at[LEFT], pistol, player.transform, pull.amount);
    }
    g_mirrored = sides::flipped();
    if (g.transform == nullptr) {   // no gun out: each hand's own "empty hand" pose ("no gun @ empty hand", then "any gun @ ...")
        for (int s = beside ? RIGHT : LEFT; s < HANDS; ++s) {
            const bool med = s == RIGHT && medhand::held();   // 2026-12-29 (F-728): "no gun @ med bottle", until it is made the empty hand's
            g_at[s] = med ? "med bottle" : "empty hand";
            if (puppet::show_spot(s, shown)) run_hand((Hand)s, "no gun", {shown}, shown, "", player.transform);
            else if (med) run_hand(RIGHT, "no gun", {"med bottle", "empty hand"}, "med bottle", "", player.transform);
            else run_hand((Hand)s, "no gun", {"empty hand"}, "empty hand", "", player.transform);
        }
        return;
    }
    const std::string gun = g.kind != nullptr ? g.kind->name : g.id;
    const Hand worker = (Hand)sides::work_hand().hand, holder = (Hand)sides::gun_hand().hand;   // left and right, or the other way round for the spare

    std::string lspot;
    auto lchain = left_chain(lspot);
    {   // 2026-12-17 (b265): while the app's HAND APPROACH walks the hand into one zone, THAT zone owns the hand. In play the
        // zone whose centre is nearest wins (leftgrip.cpp, Tefa's rule), but the approach's path into the LEMI's right-slide
        // zone runs past the small left-slide zone's centre, which then took the fingers for 5 frames out of 6 [measured
        // b264, simulator]: the zone being tuned could not be tuned.
        std::string am, aspot;
        float af = 0.0f;
        int as = 0;
        if (puppet::on() && !switches::off("approach") && approach::live_move(am, aspot, af, as) && !aspot.empty()) { lspot = aspot; lchain = {aspot}; }
        // 2027-01-01 (RE8-369): a REAL hand in a row's grip animation zone is on its way onto that row before it is in any grip zone:
        // "free" gives way to the row's "ready at" spot, as if it were in the zone (approach.cpp is live only for a row that has a move)
        else if (lspot == "free" && !switches::off("approach") && approach::live_move(am, aspot, af, as) && !aspot.empty()) { lspot = aspot; lchain = {aspot, "ready"}; }
    }
    if (!beside) {
        g_at[worker] = lspot;
        if (puppet::show_spot(worker, shown)) { lspot = shown; lchain = {shown}; }
        run_hand(worker, gun, lchain, lspot, "", player.transform);
    }

    const Trigger trigger = trigger_of(sides::gun_hand(), gun);
    float pull = -1.0f;
    std::vector<std::string> rchain;
    std::string rspot;
    // 2026-12-25 (RE8-224): the right hand off the Wolfsbane's grip, loading it: never the grip's own pose
    const bool loading = gateload::right_free();
    if (loading) { rspot = gateload::rounds() > 0 ? "round in hand" : "loading"; rchain.push_back(rspot); }
    else if (trigger.in) { if (trigger.pressed) rspot = "trigger pulled"; rchain.push_back("trigger pulled"); pull = trigger.amount; }
    g_at[holder] = rspot;
    if (puppet::show_spot(holder, shown)) { rspot = shown; rchain = {shown}; pull = -1.0f; }
    run_hand(holder, gun, rchain, rspot, loading ? std::string() : gun, player.transform, pull);
}

} // namespace vr8::handpose
