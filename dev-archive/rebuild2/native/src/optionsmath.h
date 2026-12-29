// optionsmath.h -- rebuild 2 (2026-12-29, RE8-234): THE RULES of the VR options screen, no game in them: a value and its place on the scale, what a push
// of a stick does, where each plate stands. native/tests/optionstest.cpp plays the shipped file; options.cpp feeds it the sticks.
//
// THE STICKS: the left one walks the list (up / down), the right one the settings (up / down) and changes the lit one (left / right); A flips an
// on / off row. One push = one step; held, it steps on by itself after HOLD_S, every AGAIN_S. A push counts as the way it went first, up / down or
// left / right, until the stick is back in the middle, so a slanted push never changes a value while it walks. Ends stop, nothing wraps.
#pragma once
#include "optionslist.h"

#include <algorithm>
#include <cmath>

namespace vr8::options {

constexpr float PUSH = 0.6f, BACK = 0.35f;            // a push begins past the first, is over under the second
constexpr float HOLD_S = 0.40f, AGAIN_S = 0.12f;

// ---- a value and its place on the scale: 0 = the left end ... steps = the right end
inline float value_at(const Row& r, int place) { return r.first + (r.last - r.first) * (float)std::clamp(place, 0, r.steps) / (float)r.steps; }
inline int place_of(const Row& r, float value) {
    if (!std::isfinite(value)) value = r.none;
    return std::clamp((int)std::lround((value - r.first) / (r.last - r.first) * (float)r.steps), 0, r.steps);
}

// ---- one stick: which steps it asks for on this frame
struct Push {
    enum Way : int { NONE = 0, UP, DOWN, LEFT, RIGHT, SPENT };   // SPENT: nothing more from this push, not before the stick is back in the middle
    Way way = NONE;
    float next_at = 0.0f;
    // x to the right, y up, now in seconds; the way of a step to make now, NONE = none
    Way step(float x, float y, float now) {
        if (!std::isfinite(x) || !std::isfinite(y)) { way = SPENT; return NONE; }
        const float gone = std::max(std::fabs(x), std::fabs(y));
        if (gone < BACK) { way = NONE; return NONE; }
        if (way == SPENT) return NONE;
        if (way != NONE) {
            const float along = way == UP ? y : way == DOWN ? -y : way == RIGHT ? x : -x;
            if (along < BACK) { way = SPENT; return NONE; }   // slid off its way
            if (now < next_at) return NONE;
            next_at = now + AGAIN_S;
            return way;
        }
        if (gone < PUSH) return NONE;
        way = std::fabs(y) >= std::fabs(x) ? (y > 0 ? UP : DOWN) : (x > 0 ? RIGHT : LEFT);
        next_at = now + HOLD_S;
        return way;
    }
};

// ---- the screen: which line of the list, which row of it, and where every knob stands
struct Screen {
    int page = 0;
    int lit[PAGE_COUNT] = {};                         // the lit row of each page, as it was left
    int place[ROW_COUNT] = {};                        // every row's place on its scale
    Push left, right;

    int row() const { return row_at(page, lit[page]); }

    enum class Did : int { NOTHING = 0, MOVED, CHANGED, END };   // END: a push against the end of something
    struct Result { Did did = Did::NOTHING; int row = -1; };     // CHANGED: that row has a new place

    void opened() { left.way = right.way = Push::SPENT; }   // a stick still pushed as it opens does nothing until it was let go

    Result change(int r, int by) {
        const int to = std::clamp(place[r] + by, 0, ROWS[r].steps);
        if (to == place[r]) return {Did::END, r};
        place[r] = to;
        return {Did::CHANGED, r};
    }
    Result walk(int& at, int by, int count) {
        const int to = std::clamp(at + by, 0, count - 1);
        if (to == at) return {Did::END, -1};
        at = to;
        return {Did::MOVED, -1};
    }
    // a_pressed: A went down on this frame
    Result step(float lx, float ly, float rx, float ry, bool a_pressed, float now) {
        const Push::Way l = left.step(lx, ly, now), r = right.step(rx, ry, now);
        if (l == Push::UP || l == Push::DOWN) return walk(page, l == Push::UP ? -1 : 1, PAGE_COUNT);
        if (r == Push::UP || r == Push::DOWN) return walk(lit[page], r == Push::UP ? -1 : 1, rows_of(page));
        if (r == Push::LEFT || r == Push::RIGHT) return change(row(), r == Push::LEFT ? -1 : 1);
        if (a_pressed && ROWS[row()].kind == Kind::ONOFF) return change(row(), place[row()] != 0 ? -1 : 1);
        return {};
    }
};

// ---- where things stand: picture points from the sheet's MIDDLE, to the right and up
struct Spot { float x, y; };
constexpr Spot from_middle(float x, float y) { return {x - SHEET_W * 0.5f, SHEET_H * 0.5f - y}; }
constexpr Spot entry_spot(int n) { return from_middle(LIST_X + LIST_W * 0.5f, TOP + n * (float)(ENTRY_H + ENTRY_GAP) + ENTRY_H * 0.5f); }
constexpr Spot row_spot(int n) { return from_middle(ROW_X + ROW_W * 0.5f, TOP + n * (float)(ROW_H + ROW_GAP) + ROW_H * 0.5f); }
// ... and on a strip, from the STRIP's middle
constexpr float SCALE_LONG = (float)(SCALE_X1 - SCALE_X0);
inline Spot bar_spot() { return {SCALE_X0 - ROW_W * 0.5f, 0.0f}; }                              // its left end
inline float filled(const Row& r, int place) { return (float)std::clamp(place, 0, r.steps) / (float)r.steps; }   // the bar's length, 0..1 of the scale
inline Spot knob_spot(const Row& r, int place) { return {bar_spot().x + SCALE_LONG * filled(r, place), 0.0f}; }
inline Spot mark_spot(int place) { return {WORD_X + WORD_STEP * (float)place - ROW_W * 0.5f, -(float)MARK_Y}; }

} // namespace vr8::options
