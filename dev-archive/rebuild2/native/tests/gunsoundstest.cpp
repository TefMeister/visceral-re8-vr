// gunsoundstest.cpp -- the shipped rules of the handling sounds (src/gunsoundsmath.h), no game (2026-12-25, RE8-226).
//   gunsoundstest          the checks          gunsoundstest --list     every gun, moment, sound (to hold against the kept logs)
#include "../src/gunsoundsmath.h"

#include <cstdio>
#include <cstring>

using namespace vr8::gunsoundsmath;

namespace {
int g_checks = 0, g_failed = 0;
void check(bool ok, const char* what) { ++g_checks; if (!ok) { ++g_failed; std::printf("FAIL %s\n", what); } }

// names and numbers side by side as the game itself gave them (the old build's kept logs and its gun survey)
struct Known { const char* name; uint32_t id; };
const Known KNOWN[] = {
    {"RI3046_SE_RELOAD_A", 1786646228u}, {"RI3046_SE_RELOAD_B", 2121001178u}, {"RI3046_SE_RELOAD_C", 3326354725u}, {"RI3046_SE_RELOAD_D", 2079149791u},
    {"RI3046_SE_RELOAD_E", 1178490312u}, {"RI3046_SE_RELOAD_F", 3043993691u}, {"RI_SE_SHOTGUN_MVT_PUMP", 3138231974u}, {"RI_SE_SHOTGUN_SHELL", 2908618300u},
    {"RI3042_SE_GRAB_LEVER", 3835880431u}, {"RI_SE_SHOTGUN_PICKUP_I", 3430096898u}, {"RI_SE_SHOTGUN_PICKUP_H", 1762366329u},
    {"RI_SE_SHOTGUN_HAND_RELOAD_A", 3713528881u}, {"RI3042_SE_RELOAD_A", 1306247460u}, {"RI3042_SE_RELOAD_B", 2626270253u},
    {"RI3040_SE_RELOAD_A", 4011733426u}, {"RI3040_SE_RELOAD_B", 1723664427u}, {"RI3040_SE_RELOAD_C", 3748353186u}, {"RI3040_SE_RELOAD_D", 599071332u},
    {"RI3040_SE_RELOAD_E", 1375402122u}, {"RI3047_SE_RELOAD_A", 4094454040u}, {"RI3047_SE_RELOAD_B", 999252073u}, {"RI3047_SE_RELOAD_C", 1860130758u},
    {"RI3047_SE_RELOAD_D", 527011809u}, {"RI3117_SE_RELOAD_E", 696504162u}, {"RI3117_SE_RELOAD_F", 3903860849u}, {"RI3047_SE_GET_WEP_D", 2826146651u},
    {"RI3047_SE_GET_WEP_B", 1083173504u}, {"RI3048_SE_RELOAD_A", 2654909845u}, {"RI3048_SE_RELOAD_B", 3994740882u}, {"RI3048_SE_RELOAD_C", 1028693329u},
    {"RI3113_SE_RELOAD_A", 1675735353u}, {"RI3113_SE_RELOAD_B", 949146101u}, {"RI3023_SE_RELOAD_START", 1523159280u}, {"RI3023_SE_RELOAD_A", 20648496u},
    {"RI3023_SE_RELOAD_B", 194076821u}, {"RI3023_SE_RELOAD_END", 3941260967u}, {"RI3008_SE_RELOAD_BULLET", 315834017u}, {"RI3008_SE_EJECT_BULLET", 719712247u},
    {"RI3008_SE_MVT_CYLINDER_ROLL", 372434422u}, {"RI3008_SE_MVT_PRE_SHOT", 740255369u},
};

void table() {
    for (const Known& k : KNOWN) check(hash_name(std::string("SND_MOT_") + k.name) == k.id, k.name);
    Table t;
    check(t.read(BUILT_IN) == 0, "every built-in line makes sense");
    for (const auto& [key, list] : t.rows())
        for (const Sound& s : list) {
            bool known = false;
            for (const Known& k : KNOWN) known |= k.id == s.id;
            check(known, (std::to_string(key.first) + " " + MOMENT_NAME[key.second] + ": " + s.name + " is a sound the game gave").c_str());
        }
    const auto* c = t.find(3046, Moment::SLIDE_BACK);
    check(c != nullptr && c->size() == 2 && (*c)[1].id == 2079149791u, "the LEMI's slide at the back: C and D");
    c = t.find(3036, Moment::PUMP_BACK);
    check(c != nullptr && c->size() == 1 && (*c)[0].stop_ms == 220 && (*c)[0].id == 3138231974u, "the M1897's pump: cut at 220 ms, the cut not part of the name");
    check(t.find(3021, Moment::ROUND_IN) == t.find(3036, Moment::ROUND_IN) && t.find(3021, Moment::ROUND_IN) != nullptr, "the W870 takes the M1897's");
    c = t.find(3116, Moment::DRY);
    check(c != nullptr && c->empty(), "the Handcannon's empty click: none of its own, though the Wolfsbane has one");
    check(t.find(3116, Moment::ROUND_IN) == t.find(3008, Moment::ROUND_IN), "... its rounds are the Wolfsbane's");
    check(t.find(3008, Moment::OPENS) == nullptr && t.find(9999, Moment::MAG_IN) == nullptr, "no line = nullptr");

    check(t.read("3046 mag-in 123 RI3046_SE_RELOAD_A@50 # by ear\r\n\n  # nothing\n3046 slide-home none\n") == 0, "a file's lines");
    c = t.find(3046, Moment::MAG_IN);
    check(c != nullptr && c->size() == 2 && (*c)[0].id == 123u && (*c)[1].stop_ms == 50, "the file wins, a number is a sound too");
    c = t.find(3135, Moment::SLIDE_HOME);
    check(c != nullptr && c->empty(), "... and reaches the gun's copies");
    check(t.read("3046 mag-inn X\nhello\n3046 mag-in\n3046 = 3046\n3046 mag-in X@\n3046 mag-in X@9999\n0 mag-in X\n") == 7, "seven lines of nonsense, seven told");
    c = t.find(3046, Moment::MAG_IN);
    check(c != nullptr && c->size() == 2, "... and nothing changed by them");
    t.read("3046 = 3040\n3040 = 3046\n");
    check(t.find(3046, Moment::OPENS) == nullptr, "two guns pointing at each other: it ends");
    check(gun_number("ri3046_Inventory") == 3046 && gun_number("ri3046") == 3046 && gun_number("ri30") == 0 && gun_number("knife_1234") == 0, "the gun's number");
}

constexpr unsigned BACK = bit(Moment::SLIDE_BACK), HOME = bit(Moment::SLIDE_HOME);
void strokes() {
    Stroke s;
    unsigned all = 0;
    for (float p = 0.0f; p < 0.84f; p += 0.05f) all |= s.step(Part::SLIDE, true, p, 0);
    check(all == 0, "pulling: nothing until it is at the back");
    check(s.step(Part::SLIDE, true, 0.9f, 0) == BACK, "at the back: the click");
    check(s.step(Part::SLIDE, true, 1.0f, 0) == 0 && s.step(Part::SLIDE, true, 0.8f, 0) == 0 && s.step(Part::SLIDE, true, 0.9f, 0) == 0, "a hand that trembles there: one click");
    check(s.step(Part::SLIDE, false, 0.5f, 0) == 0 && s.step(Part::SLIDE, false, 0.0f, 0) == HOME, "let go: it slams home once");
    check(s.step(Part::SLIDE, false, 0.0f, 0) == 0, "... once");
    check(s.step(Part::SLIDE, false, 1.0f, 0) == 0 && s.step(Part::SLIDE, false, 0.0f, 0) == 0, "a shot runs the slide by itself: the game's own sound, not ours");
    s.step(Part::SLIDE, true, 0.0f, 0); s.step(Part::SLIDE, true, 0.7f, 0);
    check(s.step(Part::SLIDE, false, 0.0f, 0) == 0, "half a pull: nothing");
    check(s.step(Part::SLIDE, true, 1.0f, 0) == 0, "an empty gun's slide is back already when it is taken: no click");
    check(s.step(Part::SLIDE, false, 1.0f, 0) == 0, "... let go, the game still holds it: nothing");
    check(s.step(Part::SLIDE, false, 0.05f, 0) == HOME, "... racked: it goes home");
    s.step(Part::SLIDE, true, 0.9f, 0); s.reset();
    check(s.step(Part::SLIDE, false, 0.0f, 0) == 0, "another gun: the old one's stroke is forgotten");

    Stroke p;
    p.step(Part::PUMP, true, 0.0f, 0);
    check(p.step(Part::PUMP, true, 0.86f, 0) == bit(Moment::PUMP_BACK), "the pump at the back");
    check(p.step(Part::PUMP, true, 0.4f, 0) == 0 && p.step(Part::PUMP, true, 0.29f, 0) == bit(Moment::PUMP_FORWARD), "... forward, still in the hand");
    check(p.step(Part::PUMP, true, 0.9f, 0) == bit(Moment::PUMP_BACK), "... and straight back again");

    Stroke b;
    all = 0;
    for (float l = 0.0f; l < 0.99f; l += 0.1f) all |= b.step(Part::BOLT, true, 0, l);
    check(all == 0 && b.step(Part::BOLT, true, 0, 1) == bit(Moment::BOLT_UP), "the bolt turned up");
    check(b.step(Part::BOLT, true, 0.5f, 1) == 0 && b.step(Part::BOLT, true, 0.9f, 1) == bit(Moment::BOLT_BACK), "... back");
    check(b.step(Part::BOLT, true, 0.2f, 1) == 0 && b.step(Part::BOLT, true, 0.0f, 1) == bit(Moment::BOLT_FORWARD), "... forward");
    check(b.step(Part::BOLT, true, 0, 0.5f) == 0 && b.step(Part::BOLT, true, 0, 0) == bit(Moment::BOLT_DOWN) && b.step(Part::BOLT, false, 0, 0) == 0, "... down");
}

void magazines() {
    const unsigned out = bit(Moment::MAG_OUT), in = bit(Moment::MAG_IN);
    const auto run = [](std::initializer_list<int> codes) { Magazine m; std::string s; for (const int c : codes) { const unsigned o = m.step(c); s += o == bit(Moment::MAG_OUT) ? 'O' : o == bit(Moment::MAG_IN) ? 'I' : o ? '?' : '.'; } return s; };
    check(run({0, 0, 1, 2, 2, 6, 7, 0, 0}) == "..O....I.", "out by hand, back in along its path");
    check(run({0, 3, 3, 4, 2, 5, 0}) == ".O....I", "dropped, a fresh one goes in");
    check(run({0, 1, 0}) == ".OI", "let go before it was out: back in");
    check(run({0, 10, 11, 15, 20}) == "..O.I", "two magazines: the spare in the hand, the old one out, the spare in");
    check(run({0, 4, 4, 2, 5, 0}) == ".....I", "a gun that comes back without its magazine: no sound for that");
    check(run({2, 2, 0}) == "..I" && run({4, 0}) == ".." && run({3, 0}) == "..", "first look: nothing; none -> seated is a load, not a hand");
    Magazine m;
    m.step(2); m.reset();
    check(m.step(0) == 0 && m.step(1) == out && m.step(0) == in, "another gun: the old one's magazine is forgotten");
}

void dry() {
    using S = Dry::Says;
    Dry d;
    check(d.step(true, true, false, 0, 0, 0.0f) == S::NOTHING && d.step(true, true, false, 0, 0, 1.0f) == S::NOTHING, "held when first looked at: not a press");
    d.step(false, true, false, 0, 0, 1.1f);
    check(d.step(true, true, false, 0, 5, 2.0f) == S::NOTHING && d.step(true, true, false, 0, 5, 2.1f) == S::NOTHING, "empty: the game gets its moment");
    check(d.step(true, true, false, 0, 5, 2.13f) == S::CLICK && d.step(true, true, false, 0, 5, 2.2f) == S::NOTHING, "... it said nothing: one click");
    d.step(false, true, false, 0, 5, 3.0f); d.step(true, true, false, 0, 5, 3.1f);
    check(d.step(false, true, false, 0, 6, 3.25f) == S::GAME_SPOKE, "... it spoke: ours stays quiet");
    check(d.step(true, true, true, 3, 6, 4.0f) == S::CLICK, "a pump due: the game never gets the trigger, so it clicks at once");
    d.step(false, true, true, 3, 6, 4.05f);
    check(d.step(true, true, true, 3, 6, 4.1f) == S::NOTHING, "a press before the last click is over: quiet");
    d.step(false, true, true, 3, 6, 4.2f);
    check(d.step(true, true, true, 3, 6, 4.3f) == S::CLICK, "... after it: again");
    d.step(false, true, false, 1, 6, 5.0f);
    check(d.step(true, true, false, 1, 6, 5.1f) == S::NOTHING && d.step(true, true, false, 0, 6, 5.3f) == S::NOTHING, "the last round: it fires, and that press never clicks");
    d.step(false, true, false, -1, 6, 6.0f);
    check(d.step(true, true, false, -1, 6, 6.1f) == S::NOTHING, "rounds not known: quiet");
    d.step(false, true, false, 0, 6, 7.0f); d.step(true, true, false, 0, 6, 7.1f); d.step(true, false, false, 0, 6, 7.15f);
    check(d.step(true, true, false, 0, 6, 7.3f) == S::NOTHING, "a screen opened while it waited: dropped");
    int clicks = 0;
    Dry fast;
    fast.step(false, true, false, 0, 0, 9.9f);
    for (int i = 0; i < 40; ++i) clicks += fast.step((i / 10) % 2 == 0, true, false, 0, 0, 10.0f + 0.01f * (float)i) == S::CLICK;
    check(clicks == 2, "two quick presses, two clicks");
}

void foley() {
    check(quiet(true, false, 2422) && !quiet(false, false, 2422), "after the shot: quiet on a pump or bolt gun only");
    check(!quiet(true, false, 2500) && !quiet(true, false, 2100) && !quiet(true, false, 0), "... its other motions keep their sounds");
    check(quiet(false, true, 2100) && quiet(false, true, 2421) && !quiet(false, true, 2422) && !quiet(false, false, 2100), "the Wolfsbane in the left hand: no raise or lower clicks, its shot stays");
}
} // namespace

int main(int argc, char** argv) {
    if (argc > 1 && !std::strcmp(argv[1], "--list")) {
        Table t;
        t.read(BUILT_IN);
        std::map<int, int> guns = t.bases();
        for (const auto& [key, list] : t.rows()) guns[key.first] = 0;
        for (const auto& [gun, base] : guns)
            for (int m = 0; m < (int)Moment::COUNT; ++m)
                if (const auto* list = t.find(gun, (Moment)m))
                    for (const Sound& s : *list) std::printf("%d %s %u %s\n", gun, MOMENT_NAME[m], s.id, s.name.c_str());
        return 0;
    }
    table(); strokes(); magazines(); dry(); foley();
    std::printf("gunsoundstest: %d checks, %d failed\n", g_checks, g_failed);
    return g_failed != 0;
}
