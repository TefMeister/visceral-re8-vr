// optionstest.cpp -- the VR options screen's shipped rules (RE8-234: src/optionslist.h, optionsmath.h, optionsfile.cpp), no game: the table against
// the parts that read the files, the sticks played through, the settings files written and read back WITH THE PARTS' OWN READING.
#define _CRT_SECURE_NO_WARNINGS
#include "../src/optionsfile.h"
#include "../src/optionsmath.h"
#include "../src/smoothmath.h"
#include "../src/steadylight.h"

#include <cstdio>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <initializer_list>
#include <limits>
#include <sstream>

using namespace vr8::options;
static int checks = 0, fails = 0;
static void check(bool ok, const char* what) { ++checks; if (!ok) { ++fails; std::printf("FAIL %s\n", what); } }
static int row_of(const char* word) { for (int i = 0; i < ROW_COUNT; ++i) if (std::strcmp(ROWS[i].word, word) == 0) return i; return -1; }
static float none_of(const char* word) { const int i = row_of(word); return i >= 0 ? ROWS[i].none : -999.0f; }

static void table() {
    const vr8::smoothmath::Settings s;
    check(none_of("right") == s.right && none_of("left") == s.left, "the hands' numbers with no file are the smoothing's own");
    check(none_of("single") == (float)s.single && none_of("melee") == (float)s.melee && none_of("throw") == (float)s.thrown && none_of("bare") == (float)s.bare, "... and the four switches'");
    check(ROWS[row_of("right")].last == vr8::smoothmath::MAX_STRENGTH && ROWS[row_of("left")].last == vr8::smoothmath::MAX_STRENGTH, "the scale ends where the smoothing does");
    const vr8::steadylight::Settings l;
    check(none_of("hold") == (float)l.hold && none_of("ev") == l.ev && none_of("contrast") == l.contrast && none_of("grading") == (float)l.grading, "the light's are the light's own");
    char say[160];
    for (int i = 0; i < ROW_COUNT; ++i) {
        const Row& r = ROWS[i];
        bool all = true;
        for (int p = 0; p <= r.steps; ++p) all = all && place_of(r, value_at(r, p)) == p;
        std::snprintf(say, sizeof say, "%s: every place of its scale is found again from its value", r.label);
        check(all, say);
        std::snprintf(say, sizeof say, "%s: the value with no file stands on a mark of the scale", r.label);
        check(std::fabs(value_at(r, place_of(r, r.none)) - r.none) < 1e-4f, say);
        check(place_of(r, std::numeric_limits<float>::quiet_NaN()) == place_of(r, r.none), "not a number: as with no file");
        if (r.file == File::LIGHT) {                          // the light refuses a number it cannot mean: no place of a scale may be one
            bool taken = true;
            for (int p = 0; p <= r.steps; ++p) {
                vr8::steadylight::Settings got;
                char line[64];
                std::snprintf(line, sizeof line, "%s %g", r.word, value_at(r, p));
                taken = taken && vr8::steadylight::read_line(line, got);
            }
            std::snprintf(say, sizeof say, "%s: the light takes every value of the scale", r.label);
            check(taken, say);
        }
    }
    const Row& ev = ROWS[row_of("ev")];
    check(value_at(ev, ev.steps) < value_at(ev, 0), "brightness: to the right is brighter (a smaller ev)");
    int seen = 0;
    for (int p = 0; p < PAGE_COUNT; ++p) for (int n = 0; n < rows_of(p); ++n) { check(ROWS[row_at(p, n)].page == p, "row_at gives that page's row"); ++seen; }
    check(seen == ROW_COUNT, "every row is reached through its page");
}

static void parts() {
    int seen[PART_COUNT] = {};
    for (int p = 0; p < PAGE_COUNT; ++p) for (bool lit : {false, true}) ++seen[part_entry(p, lit)];
    for (int r = 0; r < ROW_COUNT; ++r) for (bool lit : {false, true}) {
        if (ROWS[r].kind == Kind::ONOFF) for (int place : {0, 1}) ++seen[part_row(r, lit, place)];
        else { ++seen[part_row(r, lit, 0)]; check(part_row(r, lit, 7) == part_row(r, lit, 0), "a slider's strip is the same picture wherever its knob stands"); }
    }
    for (int p : {PART_KNOB, PART_BAR, PART_MARK}) ++seen[p];
    bool once = true;
    for (int n : seen) once = once && n == 1;
    check(once, "every part of the model is one picture's, none twice, none left over");
}

static void where() {
    for (int n = 0; n < ROWS_MOST; ++n) {
        const Spot s = row_spot(n);
        check(s.x - ROW_W / 2 > entry_spot(0).x + LIST_W / 2 && s.x + ROW_W / 2 < SHEET_W / 2 && s.y - ROW_H / 2 > -SHEET_H / 2 + 80, "a row stands on the sheet, right of the list, above the bottom line of words");
    }
    check(entry_spot(PAGES_MOST - 1).y - ENTRY_H / 2 > -SHEET_H / 2 + 80, "eight lines of the list fit above it too");
    const Row& r = ROWS[row_of("right")];
    check(knob_spot(r, 0).x == bar_spot().x && std::fabs(knob_spot(r, r.steps).x - (SCALE_X1 - ROW_W / 2)) < 1e-3f, "the knob runs from the scale's one end to the other");
    check(knob_spot(r, 5).x == (knob_spot(r, 0).x + knob_spot(r, 10).x) / 2, "... half way at half");
    check(filled(r, 0) == 0.0f && filled(r, r.steps) == 1.0f, "the bar is empty and full there");
    check(mark_spot(1).x - mark_spot(0).x == WORD_STEP && mark_spot(0).y < 0, "the mark stands under Off, then under On");
}

static void sticks() {
    using Did = Screen::Did;
    Screen s;
    float t = 10.0f;
    auto still = [&] { s.step(0, 0, 0, 0, false, t += 0.05f); };
    s.opened(); still();
    check(s.page == 0 && s.row() == 0, "it opens on the first line and its first row");
    check(s.step(0, 0, 0, -1, false, t).did == Did::MOVED && s.row() == 1, "right stick down: the next row, at once");
    check(s.step(0, 0, 0, -1, false, t + 0.39f).did == Did::NOTHING, "held: nothing yet at 0.39 s");
    check(s.step(0, 0, 0, -1, false, t + 0.41f).did == Did::MOVED && s.row() == 2, "... on at 0.4 s");
    check(s.step(0, 0, 0, -1, false, t + 0.45f).did == Did::NOTHING && s.step(0, 0, 0, -1, false, t + 0.54f).did == Did::MOVED, "... then every 0.12 s");
    t += 1.0f; still();
    check(s.step(0, 0, 0, 1, false, t).did == Did::MOVED && s.row() == 2, "up: back one"); still();
    s.lit[0] = 0; s.place[0] = 4;
    check(s.step(0, 0, 0.7f, 0.5f, false, t).did == Did::CHANGED && s.place[0] == 5 && s.lit[0] == 0, "a slanted push to the right: the value, never the row");
    check(s.step(0, 0, 0.5f, 1.0f, false, t + 0.1f).did == Did::NOTHING && s.lit[0] == 0, "... and rolling it upwards does not walk");
    check(s.step(0, 0, 0.1f, 1.0f, false, t + 0.2f).did == Did::NOTHING && s.step(0, 0, 0, 1, false, t + 3.0f).did == Did::NOTHING, "... not even held there: it must come back to the middle first");
    t += 4.0f; still();
    check(s.step(0, 0, -0.5f, 0, false, t).did == Did::NOTHING, "half a push is none"); still();
    s.place[0] = 0;
    { const auto r = s.step(0, 0, -1, 0, false, t); check(r.did == Did::END && r.row == 0 && s.place[0] == 0, "left at the left end: the end, no change"); } still();
    s.place[0] = ROWS[0].steps;
    check(s.step(0, 0, 1, 0, false, t).did == Did::END && s.place[0] == ROWS[0].steps, "right at the right end: the same"); still();
    check(s.step(0, 0, 0, 0, true, t).did == Did::NOTHING, "A on a slider: nothing");
    s.lit[0] = 3; s.place[3] = 0;
    { const auto r = s.step(0, 0, 0, 0, true, t); check(r.did == Did::CHANGED && r.row == 3 && s.place[3] == 1, "A on an on / off row: on"); }
    check(s.step(0, 0, 0, 0, true, t).did == Did::CHANGED && s.place[3] == 0, "... and off again");
    check(s.step(0, 0, 1, 0, false, t).did == Did::CHANGED && s.place[3] == 1, "the stick to the right: on"); still();
    check(s.step(0, 0, 1, 0, false, t).did == Did::END && s.place[3] == 1, "... already on: stays on"); still();
    check(s.step(0, -1, 0, 0, false, t).did == Did::MOVED && s.page == 1 && s.row() == row_at(1, 0), "left stick down: the next line of the list"); still();
    check(s.step(0, 1, 0, 0, false, t).did == Did::MOVED && s.page == 0 && s.lit[0] == 3, "... and back: the row lit there is still the one"); still();
    check(s.step(0, 1, 0, 0, false, t).did == Did::END && s.page == 0, "up at the top of the list: the end"); still();
    check(s.step(1, 0, 0, 0, false, t).did == Did::NOTHING, "the left stick sideways: nothing"); still();
    s.lit[0] = rows_of(0) - 1;
    check(s.step(0, 0, 0, -1, false, t).did == Did::END && s.lit[0] == rows_of(0) - 1, "down at the last row: the end"); still();
    s.opened();
    check(s.step(0, -1, 1, 0, false, t).did == Did::NOTHING && s.step(0, -1, 1, 0, false, t + 5).did == Did::NOTHING, "sticks still pushed as it opens do nothing, however long");
    s.step(0, 0, 0, 0, false, t + 5.1f);
    check(s.step(0, -1, 0, 0, false, t + 5.2f).did == Did::MOVED, "... let go once, they work");
    const float nan = std::numeric_limits<float>::quiet_NaN();
    Screen n; n.opened(); n.step(0, 0, 0, 0, false, 1);
    check(n.step(nan, nan, nan, nan, false, 2).did == Did::NOTHING && n.page == 0, "a stick that gives no number: nothing");
}

static float smooth_reads(const std::string& text, const char* word, float none) {   // smoothgate.cpp's way of reading a line
    std::istringstream in(text);
    std::string line;
    float v = none;
    while (std::getline(in, line)) {
        line = line.substr(0, line.find('#'));
        char w[48];
        float a = 0;
        if (std::sscanf(line.c_str(), "%47s %f", w, &a) == 2 && std::strcmp(w, word) == 0) v = a;
    }
    return v;
}

static void files() {
    const std::string light = "# the light\r\nhold 1          # 1 = held\r\nev 6.4          # how bright: ev 3 would be brighter\r\ncontrast 1.2    # the game has 1.0\r\ngrading 0\r\n";
    float v = 0;
    check(number_in(light, "ev", v) && v == 6.4f, "ev is read, its comment is not");
    check(!number_in(light, "gradin", v) && !number_in(light, "light", v), "half a word, a word in a comment: no line of ours");
    check(with_number(light, "ev", 6.0f) == "# the light\r\nhold 1          # 1 = held\r\nev 6          # how bright: ev 3 would be brighter\r\ncontrast 1.2    # the game has 1.0\r\ngrading 0\r\n", "one number changed, every other byte as it was");
    check(with_number(light, "grading", 1) == light.substr(0, light.size() - 3) + "1\r\n", "the last line too");
    check(with_number(light, "ev", 6.4f) == light, "the same number: the same file");
    check(with_number("right 4", "left", 7) == "right 4\nleft 7\n", "a missing line goes to the end, the line before it is closed first");
    check(with_number("right 2\nright 5\n", "right", 3) == "right 2\nright 3\n", "a word there twice: the last one counts for the parts, that one is changed");
    check(with_number("#right 9\n", "right", 3) == "#right 9\nright 3\n", "a line switched off by # stays off");
    check(with_number("right\nleft 4\n", "right", 3) == "right\nleft 4\nright 3\n", "a word with no number is not the next line's number");
    const std::string fresh = with_number("", "melee", 1);
    check(fresh[0] == '#' && smooth_reads(fresh, "melee", 0) == 1 && smooth_reads(fresh, "right", 4) == 4, "a new file: one comment and the line; what it does not name stays the part's own");
    check(with_number("0.8", "", 0.5f) == "0.5" && with_number("0.8 # mine\n", "", 1.1f) == "1.1 # mine\n", "rumble.txt: the one number");
    check(with_number("", "", 0.7f) == "0.7\n" && number_in("\n 0.3", "", v) && v == 0.3f, "... new, and after an empty line");
    check(with_number("words\n", "", 0.7f) == "0.7\nwords\n", "... a file that begins with words gets the number before them (fscanf reads the first thing)");

    // every row, every place, through real files, read back the parts' way
    namespace fs = std::filesystem;
    const fs::path dir = fs::temp_directory_path() / "visceral_re8_optionstest";
    std::error_code ec;
    fs::remove_all(dir, ec); fs::create_directories(dir, ec);
    const wchar_t* const names[] = {L"smooth.txt", L"rumble.txt", L"steadylight.txt"};
    { std::ofstream(dir / names[2], std::ios::binary) << light; }
    bool wrote = true, same = true;
    for (int i = 0; i < ROW_COUNT; ++i)
        for (int p = ROWS[i].steps; p >= 0; --p) {
            const std::wstring path = (dir / names[(int)ROWS[i].file]).wstring();
            const float want = value_at(ROWS[i], p);
            std::string text;
            wrote = wrote && load(path, text) && store(path, with_number(text, ROWS[i].word, want));
            wrote = wrote && load(path, text);
            float got = -99;
            if (ROWS[i].file == File::RUMBLE) std::sscanf(text.c_str(), "%f", &got);
            else if (ROWS[i].file == File::SMOOTH) got = smooth_reads(text, ROWS[i].word, -99);
            else {
                vr8::steadylight::Settings s;
                std::istringstream in(text);
                for (std::string line; std::getline(in, line);) vr8::steadylight::read_line(line.c_str(), s);
                got = std::strcmp(ROWS[i].word, "ev") == 0 ? s.ev : std::strcmp(ROWS[i].word, "contrast") == 0 ? s.contrast : std::strcmp(ROWS[i].word, "hold") == 0 ? (float)s.hold : (float)s.grading;
            }
            same = same && std::fabs(got - want) < 1e-4f && place_of(ROWS[i], got) == p;
        }
    check(wrote, "every row at every place is written and read again");
    check(same, "... and the part reads what the screen showed");
    { std::string text; load((dir / names[2]).wstring(), text); check(text.find("# how bright: ev 3 would be brighter") != std::string::npos, "the comments are still there after all of it"); }
    check(!fs::exists(dir / L"smooth.txt.new"), "no half file is left lying about");
    { std::string text = "x"; check(load((dir / L"nothing.txt").wstring(), text) && text.empty(), "no file: an empty text, and that is fine"); }
    { std::string text; check(!load(dir.wstring(), text), "there and not readable: false, so it is never written over"); }
    fs::remove_all(dir, ec);
}

int main() {
    table(); parts(); where(); sticks(); files();
    std::printf("optionstest: %d checks, %d failed\n", checks, fails);
    return fails == 0 ? 0 : 1;
}
