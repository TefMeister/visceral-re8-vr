// cardnumstest.cpp -- the shipped ammo line of a weapon card (src/cardnumsmath.h), checked by reading it back off the card. No game.
#include "../src/cardnumsmath.h"
#include <cstdio>
#include <string>

using namespace vr8::cardnumsmath;
static int fails = 0, checks = 0;
static void check(bool ok, const std::string& what) { ++checks; if (!ok) { std::printf("FAIL %s\n", what.c_str()); ++fails; } }

// what an eye reads: the seven places from left to right (three, the plus, three), then the middle's own three; '.' = empty, '!' = two at once
static std::string seen(const Parts& p) {
    auto digit = [&](int first) { char c = '.'; for (int d = 0; d < 10; ++d) if (p[first + d]) c = c == '.' ? char('0' + d) : '!'; return c; };
    auto put = [&](char c, int part, char s) { return !p[part] ? c : c == '.' ? s : '!'; };
    std::string s;
    for (int i = PLACES - 1; i >= 0; --i) s += i == 0 ? put(digit(LOADED_FIRST), LOADED_DASH, '-') : digit(LOADED_FIRST + i * 10);
    s += p[PLUS] ? '+' : '.';
    for (int i = 0; i < PLACES; ++i) s += i == 0 ? put(digit(CARRIED_FIRST), CARRIED_DASH, '-') : digit(CARRIED_FIRST + i * 10);
    return s + "|" + digit(TENS_FIRST) + digit(ONE_FIRST) + digit(UNITS_FIRST);
}
static void is(Kind k, int loaded, int carried, const char* want, const char* what) {
    const std::string got = seen(line(k, loaded, carried));
    check(got == want, std::string(what) + ": reads " + got + ", should be " + want);
}

int main() {
    const char* const nothing = ".......|...";
    is(Kind::GUN, 10, 30, ".10+30.|...", "the approved picture, 10 + 30");
    is(Kind::GUN, 5, 20, "..5+20.|...", "one digit in the gun ends at the plus");
    is(Kind::GUN, 7, 118, "..7+118|...", "three digits carried begin at the plus");
    is(Kind::GUN, 100, 5, "100+5..|...", "three digits in the gun");
    is(Kind::GUN, 0, 0, "..0+0..|...", "an empty gun and an empty case say so");
    is(Kind::GUN, 101, 101, "101+101|...", "a nought in the middle stays");
    is(Kind::GUN, 1000, 12345, "999+999|...", "more than three digits: 999");
    is(Kind::GUN, -1, 30, "..-+30.|...", "the gun's rounds not known: a dash there");
    is(Kind::GUN, 10, -1, ".10+-..|...", "the case's not known: a dash there");
    is(Kind::GUN, -1, -1, nothing, "neither known: no line");
    is(Kind::COUNT, -1, 4, ".......|.4.", "four pipe bombs, in the middle");
    is(Kind::COUNT, 9, 4, ".......|.4.", "a count takes no notice of rounds in a gun");
    is(Kind::COUNT, -1, 12, ".......|1.2", "twelve of them");
    is(Kind::COUNT, -1, 0, ".......|.0.", "no med drink left: 0");
    is(Kind::COUNT, -1, 150, ".......|9.9", "the middle has two places: 99");
    is(Kind::COUNT, -1, -1, nothing, "not known: no line");
    is(Kind::NONE, 10, 30, nothing, "the knife");
    is(Kind::BY_ITEM, 10, 30, nothing, "a kind nobody settled");
    // every number a card can show reads back as itself, on both sides
    for (int n = 0; n <= 999; ++n) {
        const std::string t = std::to_string(n), gap(3 - t.size(), '.');
        is(Kind::GUN, n, 999 - n, (gap + t + "+" + std::to_string(999 - n) + std::string(3 - std::to_string(999 - n).size(), '.') + "|...").c_str(), "every number");
    }
    // the model's parts: each number used once and all of them below PARTS
    Parts all;
    int twice = 0;
    auto use = [&](int part) { if (part < 0 || part >= PARTS || all[part]) ++twice; else all.set(part); };
    for (int i = 0; i < PLACES * 10; ++i) { use(LOADED_FIRST + i); use(CARRIED_FIRST + i); }
    for (int i = 0; i < 10; ++i) { use(ONE_FIRST + i); use(TENS_FIRST + i); use(UNITS_FIRST + i); }
    use(PLUS); use(LOADED_DASH); use(CARRIED_DASH);
    check(twice == 0 && (int)all.count() == PARTS, "the part numbers have no double and no hole");
    std::printf("cardnumstest: %d checks, %d failed\n", checks, fails);
    return fails ? 1 : 0;
}
