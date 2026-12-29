// optionslist.h -- rebuild 2 (2026-12-29, RE8-234): THE ONE TABLE of the VR options screen: which settings there are, what they are called, where
// each is kept, and where everything stands on the sheet. No game in it. Two readers, so they cannot disagree:
//     options.cpp / optionsmath.h / optionsfile.cpp      the screen in the game (native/tests/optionstest.cpp runs the shipped rules)
//     tools/art/options_pictures.py                      bakes the plates' picture and the model (it reads the lines below as TEXT: keep
//                                                        one entry to a line, the fields in this order, the numbers as plain numbers, an f behind them at most)
//
// Tefa, 2026-12-29: "like the game's own options menu, things listed on the left and settings on the right, no 3 tabs and all that, just made
// to look like the Duke's emporium colours and font. that will give us much more flexibility to add what is needed".
// The design: modding-notes 2026-12-29c, section 7.
//
// A NEW SETTING = one line in ROWS (and in PAGES, for a new line of the list) and one run of options_pictures.py; build.sh refuses a table the
// pictures were not made from. A setting that does not work yet is not in the table at all (Tefa 2026-11-15: hidden until it works).
#pragma once
#include <iterator>

namespace vr8::options {

enum class Kind : int { SLIDER, ONOFF };
enum class File : int { SMOOTH, RUMBLE, LIGHT, COUNT };          // smooth.txt, rumble.txt, steadylight.txt

struct Page { const char* name; };
struct Row {
    int page;               // which line of the list it belongs to
    Kind kind;
    File file;
    const char* word;       // the line of the file, by its first word; "" = the file is one bare number
    float first, last;      // the value at the scale's left end and at its right end (first may be the bigger one: "ev", bigger = darker)
    int steps;              // how many steps lie between them; an on / off row has 1
    float none;             // the value with no file, or no such line in it: the part's own default (optionstest.cpp holds it against the parts)
    const char* label;
    const char* note;       // the small words under it
};

constexpr Page PAGES[] = {
    {"Hand smoothing"},
    {"Rumble"},
    {"Brightness and colour"},
};

constexpr Row ROWS[] = {
    {0, Kind::SLIDER, File::SMOOTH, "right", 0, 10, 10, 4, "Right hand", "the gun hand, every gun; 0 = off"},
    {0, Kind::SLIDER, File::SMOOTH, "left", 0, 10, 10, 4, "Left hand", "while it steers a long gun; 0 = off"},
    {0, Kind::ONOFF, File::SMOOTH, "single", 0, 1, 1, 1, "Pistols and revolvers", "one-hand guns"},
    {0, Kind::ONOFF, File::SMOOTH, "melee", 0, 1, 1, 0, "Melee weapons", "the knife"},
    {0, Kind::ONOFF, File::SMOOTH, "throw", 0, 1, 1, 0, "Throwables", "pipe bomb, mine, grenades"},
    {0, Kind::ONOFF, File::SMOOTH, "bare", 0, 1, 1, 0, "Bare hands", "nothing held, both hands"},
    {1, Kind::SLIDER, File::RUMBLE, "", 0, 1.5f, 15, 0.8f, "Rumble strength", "0 = none"},
    {2, Kind::ONOFF, File::LIGHT, "hold", 0, 1, 1, 1, "Steady brightness", "off = the game's own, drifting"},
    {2, Kind::SLIDER, File::LIGHT, "ev", 8.4f, 4.4f, 10, 6.4f, "Brightness", "darker to brighter; needs it steady"},
    {2, Kind::SLIDER, File::LIGHT, "contrast", 0.8f, 1.6f, 8, 1.2f, "Contrast", "the game's own is the third mark"},
    {2, Kind::ONOFF, File::LIGHT, "grading", 0, 1, 1, 0, "The game's colour tint", "per area, as the flat game has it"},
};

constexpr int PAGE_COUNT = (int)std::size(PAGES), ROW_COUNT = (int)std::size(ROWS);
constexpr int PAGES_MOST = 8, ROWS_MOST = 7;     // what fits under each other on the sheet: the list, and one page's rows

// WHERE IT ALL STANDS, in the sheet's own picture points from its top left corner
constexpr int SHEET_W = 2000;
constexpr int SHEET_H = 1240;
constexpr int TOP = 210;            // the first plate's top, left and right
constexpr int LIST_X = 70;
constexpr int LIST_W = 520;
constexpr int ENTRY_H = 96;
constexpr int ENTRY_GAP = 16;
constexpr int ROW_X = 650;
constexpr int ROW_W = 1280;
constexpr int ROW_H = 118;
constexpr int ROW_GAP = 14;
constexpr int SCALE_X0 = 700;       // the slider's scale inside a strip, from the strip's left edge
constexpr int SCALE_X1 = 1150;
constexpr int WORD_X = 810;         // the middle of "Off"; "On" stands WORD_STEP further
constexpr int WORD_STEP = 250;
constexpr int KNOB_W = 44;
constexpr int KNOB_H = 64;
constexpr int BAR_H = 14;
constexpr int MARK_W = 128;         // the gold line under the chosen word
constexpr int MARK_H = 10;
constexpr int MARK_Y = 33;          // its middle, down from the strip's middle

// THE MODEL (visceral/options.mesh): every plate is a mesh part of its own, by these numbers; a piece of the screen shows one of them
// (the way the ammo digits on the weapon cards work: cardnums.h). Each part lies round its own middle, 1 picture point = 1 mm; the bar begins
// at the middle and runs right, one whole scale long, so that stretching it makes it longer to the right only.
constexpr int part_entry(int page, bool lit) { return page * 2 + (lit ? 1 : 0); }
// a slider's strip: plain, lit; an on / off row's: Off chosen plain, lit, then On chosen plain, lit (the word not chosen is faint)
constexpr int parts_before(int row) { int n = PAGE_COUNT * 2; for (int i = 0; i < row; ++i) n += ROWS[i].kind == Kind::ONOFF ? 4 : 2; return n; }
constexpr int part_row(int row, bool lit, int place) { return parts_before(row) + (ROWS[row].kind == Kind::ONOFF && place != 0 ? 2 : 0) + (lit ? 1 : 0); }
constexpr int PART_KNOB = parts_before(ROW_COUNT), PART_BAR = PART_KNOB + 1, PART_MARK = PART_KNOB + 2, PART_COUNT = PART_KNOB + 3;
static_assert(PART_COUNT <= 96, "poolshow.h's PartSet holds 96 mesh parts: a second model is needed from here");

constexpr int rows_of(int page) { int n = 0; for (const Row& r : ROWS) n += r.page == page ? 1 : 0; return n; }
constexpr int row_at(int page, int n) { for (int i = 0; i < ROW_COUNT; ++i) if (ROWS[i].page == page && n-- == 0) return i; return -1; }   // the n-th row of a page
constexpr bool fits() {
    for (int p = 0; p < PAGE_COUNT; ++p) if (rows_of(p) < 1 || rows_of(p) > ROWS_MOST) return false;
    for (const Row& r : ROWS) if (r.page < 0 || r.page >= PAGE_COUNT || r.steps < 1 || (r.kind == Kind::ONOFF && (r.steps != 1 || r.first != 0 || r.last != 1))) return false;
    return PAGE_COUNT <= PAGES_MOST;
}
static_assert(fits(), "a page of the options with no row or too many, or a row that cannot be meant");

} // namespace vr8::options
