// gunsoundsmath.h -- the rules of gunsounds.cpp, dryclick.cpp and gunfoley.cpp (RE8-226), with no game in them: which sound a
// handling moment has on which gun, when a moment is reached, when the empty click plays, which of the game's own sounds go
// quiet. Tested by tests/gunsoundstest.cpp.
#pragma once
#include <cstdint>
#include <cstdlib>
#include <map>
#include <string>
#include <string_view>
#include <vector>

namespace vr8::gunsoundsmath {

// ---- the moments ------------------------------------------------------------------------------------------------
enum class Moment : int {
    SLIDE_BACK, SLIDE_HOME, PUMP_BACK, PUMP_FORWARD, BOLT_UP, BOLT_BACK, BOLT_FORWARD, BOLT_DOWN,
    MAG_OUT, MAG_IN, ROUND_IN, CASE_OUT, DRUM_TURN, OPENS, SHUTS, DRY, COUNT
};
inline constexpr const char* MOMENT_NAME[(int)Moment::COUNT] = {
    "slide-back", "slide-home", "pump-back", "pump-forward", "bolt-up", "bolt-back", "bolt-forward", "bolt-down",
    "mag-out", "mag-in", "round-in", "case-out", "drum-turn", "opens", "shuts", "dry"};
constexpr unsigned bit(Moment m) { return 1u << (int)m; }

// ---- a sound's number is its NAME's hash: murmur3, 32 bits, over the name in UTF-16LE, seed 0xFFFFFFFF -------------
constexpr uint32_t hash_name(std::string_view name) {
    uint32_t h = 0xFFFFFFFFu;
    const auto mixed = [](uint32_t k) { k *= 0xCC9E2D51u; k = (k << 15) | (k >> 17); return k * 0x1B873593u; };
    size_t i = 0;
    for (; i + 1 < name.size(); i += 2) {   // two letters = four bytes
        h ^= mixed((uint32_t)(unsigned char)name[i] | (uint32_t)(unsigned char)name[i + 1] << 16);
        h = (h << 13) | (h >> 19);
        h = h * 5u + 0xE6546B64u;
    }
    if (i < name.size()) h ^= mixed((uint32_t)(unsigned char)name[i]);
    h ^= (uint32_t)name.size() * 2u;
    h ^= h >> 16; h *= 0x85EBCA6Bu;
    h ^= h >> 13; h *= 0xC2B2AE35u;
    return h ^ (h >> 16);
}

// ---- the table: gun number + moment -> the game's own sounds --------------------------------------------------------
struct Sound { uint32_t id = 0; int stop_ms = 0; std::string name; };   // stop_ms: cut that long after its start; 0 = plays out

// One line a rule, the same in the built-in text below and in gunsounds.txt (whose lines win):
//   <gun> <moment> <sound> [<sound> ...]    a sound: its name without SND_MOT_, or its number; "@220" behind it = cut at 220 ms
//   <gun> <moment> none                     silent on purpose
//   <gun> = <other gun>                     what this gun has no line for, it takes from the other
// "#" starts a comment.
class Table {
public:
    int read(std::string_view text) {   // returns how many lines made no sense (each skipped)
        int bad = 0;
        while (!text.empty()) {
            const size_t end = text.find('\n');
            std::string_view line = text.substr(0, end);
            text = end == std::string_view::npos ? std::string_view{} : text.substr(end + 1);
            line = line.substr(0, line.find('#'));
            const std::vector<std::string> w = words(line);
            if (!w.empty() && !rule(w)) ++bad;
        }
        return bad;
    }
    // nullptr = no line for it; an empty list = "none"
    const std::vector<Sound>* find(int gun, Moment m) const {
        for (int hop = 0; hop < 3; ++hop) {
            if (const auto it = m_rows.find({gun, (int)m}); it != m_rows.end()) return &it->second;
            const auto base = m_base.find(gun);
            if (base == m_base.end()) return nullptr;
            gun = base->second;
        }
        return nullptr;
    }
    const std::map<std::pair<int, int>, std::vector<Sound>>& rows() const { return m_rows; }
    const std::map<int, int>& bases() const { return m_base; }

private:
    static std::vector<std::string> words(std::string_view s) {
        std::vector<std::string> out;
        std::string w;
        for (const char c : s) {
            if (c != ' ' && c != '\t' && c != '\r') { w += c; continue; }
            if (!w.empty()) out.push_back(w);
            w.clear();
        }
        if (!w.empty()) out.push_back(w);
        return out;
    }
    static bool number(const std::string& w, uint32_t& n) {
        if (w.empty() || w.size() > 10) return false;
        uint64_t v = 0;
        for (const char c : w) { if (c < '0' || c > '9') return false; v = v * 10 + (uint64_t)(c - '0'); }
        if (v == 0 || v > 0xFFFFFFFFull) return false;
        n = (uint32_t)v;
        return true;
    }
    static bool sound(std::string w, Sound& s) {
        if (const size_t at = w.find('@'); at != std::string::npos) {
            uint32_t ms = 0;
            if (!number(w.substr(at + 1), ms) || ms > 5000) return false;
            s.stop_ms = (int)ms;
            w.resize(at);
        }
        if (w.empty()) return false;
        s.name = w;
        if (!number(w, s.id)) s.id = hash_name("SND_MOT_" + w);
        return true;
    }
    bool rule(const std::vector<std::string>& w) {
        uint32_t gun = 0, other = 0;
        if (w.size() < 3 || !number(w[0], gun)) return false;
        if (w[1] == "=") {
            if (!number(w[2], other) || other == gun) return false;
            m_base[(int)gun] = (int)other;
            return true;
        }
        for (int m = 0; m < (int)Moment::COUNT; ++m) {
            if (w[1] != MOMENT_NAME[m]) continue;
            std::vector<Sound> list;
            if (w[2] != "none")
                for (size_t i = 2; i < w.size(); ++i) { Sound s; if (!sound(w[i], s)) return false; list.push_back(s); }
            m_rows[{(int)gun, m}] = list;
            return true;
        }
        return false;
    }
    std::map<std::pair<int, int>, std::vector<Sound>> m_rows;
    std::map<int, int> m_base;
};

// The old build's table (lua/visceral_re8_sounds.lua GUN_SOUNDS and VARIANT_OF), by name. Which sound is which move was read
// from the order each gun's own reload plays them in [measured 2026-10-24, n=1-2 a gun]; the marked ones are only a guess.
inline constexpr const char* BUILT_IN = R"(
# LEMI. Tefa 2026-10-24: "a louder click when it's all the way at the back": D joins C
3046 slide-back RI3046_SE_RELOAD_C RI3046_SE_RELOAD_D
3046 slide-home RI3046_SE_RELOAD_F
3046 mag-out RI3046_SE_RELOAD_E
3046 mag-in RI3046_SE_RELOAD_B RI3046_SE_RELOAD_A
# M1897: ONE sound holds both halves of the pump; Tefa 2026-10-24: the first half both ways, "it's more subtle"
3036 pump-back RI_SE_SHOTGUN_MVT_PUMP@220
3036 pump-forward RI_SE_SHOTGUN_MVT_PUMP@220
3036 round-in RI_SE_SHOTGUN_SHELL
# F2 Rifle
3042 bolt-up RI3042_SE_GRAB_LEVER
3042 bolt-back RI_SE_SHOTGUN_PICKUP_I
3042 bolt-forward RI_SE_SHOTGUN_PICKUP_H
3042 bolt-down RI_SE_SHOTGUN_HAND_RELOAD_A
3042 mag-out RI3042_SE_RELOAD_A
3042 mag-in RI3042_SE_RELOAD_B
# M1911
3040 mag-out RI3040_SE_RELOAD_A
3040 mag-in RI3040_SE_RELOAD_B
3040 slide-back RI3040_SE_RELOAD_C
3040 slide-home RI3040_SE_RELOAD_E RI3040_SE_RELOAD_D
# V61 Custom
3047 mag-out RI3047_SE_RELOAD_B
3047 mag-in RI3047_SE_RELOAD_C
3047 slide-back RI3047_SE_RELOAD_A
3047 slide-home RI3047_SE_RELOAD_D
# USM-AI: gun 3117's magazine, the V61's draw
3124 mag-out RI3117_SE_RELOAD_E
3124 mag-in RI3117_SE_RELOAD_F
3124 slide-back RI3047_SE_GET_WEP_D
3124 slide-home RI3047_SE_GET_WEP_B
# SYG-12, WCX, Dragoon: their handle clicks like the F2's bolt
3048 mag-out RI3048_SE_RELOAD_C
3048 mag-in RI3048_SE_RELOAD_B
3048 slide-back RI_SE_SHOTGUN_PICKUP_I
3048 slide-home RI_SE_SHOTGUN_PICKUP_H
3049 mag-out RI3048_SE_RELOAD_A
3049 mag-in RI3048_SE_RELOAD_B
3049 slide-back RI_SE_SHOTGUN_PICKUP_I
3049 slide-home RI_SE_SHOTGUN_PICKUP_H
3125 mag-out RI3113_SE_RELOAD_A
3125 mag-in RI3113_SE_RELOAD_B
3125 slide-back RI_SE_SHOTGUN_PICKUP_I
3125 slide-home RI_SE_SHOTGUN_PICKUP_H
# GM 79. case-out is a guess: the reload's one sound the old table did not use (order: START, B, A, END)
3023 opens RI3023_SE_RELOAD_START
3023 round-in RI3023_SE_RELOAD_B
3023 case-out RI3023_SE_RELOAD_A
3023 shuts RI3023_SE_RELOAD_END
# M1851 Wolfsbane. dry: its own hammer; the cover has no sound known
3008 round-in RI3008_SE_RELOAD_BULLET
3008 case-out RI3008_SE_EJECT_BULLET
3008 drum-turn RI3008_SE_MVT_CYLINDER_ROLL
3008 dry RI3008_SE_MVT_PRE_SHOT
# the same guns under another number (Mercenaries, Shadows of Rose), and guns whose reload plays another's names
3081 = 3046
3135 = 3046
3087 = 3042
3084 = 3036
3147 = 3036
3021 = 3036   # W870
3085 = 3036
3082 = 3040
3083 = 3047
3086 = 3048
3129 = 3125
3050 = 3040   # S.T.A.K.E
3122 = 3040   # Samurai Edge
3116 = 3008   # Handcannon PZ
3116 dry none # ... but whether it knows the Wolfsbane's hammer was never asked: the wav (dryclick.cpp)
)";

inline int gun_number(std::string_view id) {   // "ri3046_Inventory" -> 3046; 0 = not one of these
    if (id.size() < 6 || id[0] != 'r' || id[1] != 'i') return 0;
    int n = 0;
    for (size_t i = 2; i < 6; ++i) { if (id[i] < '0' || id[i] > '9') return 0; n = n * 10 + (id[i] - '0'); }
    return n;
}

// ---- the slide, the pump, the bolt: told from how far the part is pulled, whoever made it move ------------------------
enum class Part { NONE, SLIDE, PUMP, BOLT };
constexpr float BACK_AT = 0.85f;          // the part is at the back (rack.h FULL: the sound, the case and "worked" are one moment)
constexpr float AGAIN_AT = 0.60f;         // it must come forward under this before it can click at the back again
constexpr float SLIDE_HOME_AT = 0.10f;    // a slide has slammed home
constexpr float PUMP_HOME_AT = 0.30f;     // a pump is forward (rack.h PUMP_HOME)
constexpr float BOLT_HOME_AT = 0.08f;     // a bolt is forward (partmove.cpp's own BOLT_HOME)

class Stroke {
public:
    void reset() { *this = Stroke{}; }
    // held: a hand (or the app) has the part. pulled 0..1. lift 0..1 (a bolt's turn; 0 on other parts)
    unsigned step(Part part, bool held, float pulled, float lift) {
        unsigned out = 0;
        if (part == Part::NONE) { reset(); return 0; }
        const bool bolt = part == Part::BOLT;
        if (bolt && lift >= 0.999f && !m_up) { m_up = true; out |= bit(Moment::BOLT_UP); }
        if (held && (pulled < AGAIN_AT || (!m_held && pulled < BACK_AT))) m_can_click = true;
        if (held && pulled >= BACK_AT) {   // taken where the game already holds an empty gun's slide back: no click, but it can go home
            if (m_can_click) out |= bit(bolt ? Moment::BOLT_BACK : part == Part::PUMP ? Moment::PUMP_BACK : Moment::SLIDE_BACK);
            m_can_click = false;
            m_back = true;
        }
        if (!held) m_can_click = false;
        const float home = bolt ? BOLT_HOME_AT : part == Part::PUMP ? PUMP_HOME_AT : SLIDE_HOME_AT;
        if (m_back && pulled <= home) {
            m_back = false;
            out |= bit(bolt ? Moment::BOLT_FORWARD : part == Part::PUMP ? Moment::PUMP_FORWARD : Moment::SLIDE_HOME);
        }
        if (bolt && lift <= 0.001f && m_up) { m_up = false; out |= bit(Moment::BOLT_DOWN); }
        m_held = held;
        return out;
    }

private:
    bool m_held = false, m_can_click = false, m_back = false, m_up = false;
};

// ---- the magazine: told from reload.h's state_code() ------------------------------------------------------------------
class Magazine {
public:
    void reset() { m_was = -1; }
    unsigned step(int state_code) {   // 0 seated, 1 released, 2 in the hand, 3 falling, 4 none, 5 going in, 6 / 7 on its path; +10 / +20 a second one
        const int s = state_code % 10, was = m_was;
        m_was = s;
        if (was < 0 || s == was) return 0;
        if (was == 0 && s != 4) return bit(Moment::MAG_OUT);   // 0 -> 4 = a gun that comes back without its magazine
        if (s == 0 && was != 3 && was != 4) return bit(Moment::MAG_IN);
        return 0;
    }

private:
    int m_was = -1;
};

// ---- the empty click ----------------------------------------------------------------------------------------------------
constexpr float DRY_GAP_S = 0.15f;    // never cut the last click off (Tefa 2026-10-31); the click is 0.133 s long
constexpr float DRY_WAIT_S = 0.12f;   // the game may play an empty sound of its own: it gets this long, then ours (Tefa 2026-11-01)

class Dry {
public:
    enum class Says { NOTHING, CLICK, GAME_SPOKE };
    // can: the hands are the player's, a gun is out, the trigger has no other job now. blocked: the trigger is kept from the game
    // (a pump due, the gun open), so the game cannot answer it: no wait. loaded: -1 = not known. game_sounds: a counter
    Says step(bool trigger, bool can, bool blocked, int loaded, unsigned game_sounds, float now) {
        const bool press = trigger && !m_trigger;
        m_trigger = trigger;
        if (!can) { m_waiting = false; return Says::NOTHING; }
        if (m_waiting && now - m_at >= DRY_WAIT_S) {
            m_waiting = false;
            return game_sounds != m_sounds ? Says::GAME_SPOKE : Says::CLICK;
        }
        if (!press || !(blocked || loaded == 0) || now - m_at < DRY_GAP_S) return Says::NOTHING;
        m_at = now;
        if (blocked) return Says::CLICK;
        m_waiting = true;
        m_sounds = game_sounds;
        return Says::NOTHING;
    }

private:
    bool m_trigger = true;   // held when we first look = not a press
    bool m_waiting = false;
    float m_at = -100.0f;
    unsigned m_sounds = 0;
};

// ---- the game's own handling sounds that go quiet, by the upper body's motion number ------------------------------------
constexpr bool shot_motion(unsigned id) { return id >= 2400 && id <= 2499; }                   // the shot and what follows it
constexpr bool gun_up_motion(unsigned id) { return (id >= 2100 && id <= 2399) || id == 2421; }   // ready, aim, lowered
// hand_worked: a pump or bolt gun whose action the hand works: after its shot the game still plays the action's sounds.
// carried: the Wolfsbane is in the left hand (Tefa 2026-11-06: no raise / lower clicks then)
constexpr bool quiet(bool hand_worked, bool carried, unsigned motion) {
    return (hand_worked && shot_motion(motion)) || (carried && gun_up_motion(motion));
}

} // namespace vr8::gunsoundsmath
