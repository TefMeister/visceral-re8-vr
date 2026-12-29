// lighttest.cpp -- steadylight.txt's lines (steadylight_file.cpp)
#include "../src/steadylight.h"
#include <cstdio>
using namespace vr8::steadylight;
static int checks = 0, fails = 0;
static void check(bool ok, const char* what) { ++checks; if (!ok) { ++fails; std::printf("FAIL %s\n", what); } }
int main() {
    Settings s;
    check(s.hold && s.ev == 6.4f && s.contrast == 1.2f && !s.grading, "no file = what Tefa wore on 2026-10-29");
    check(read_line("hold 0   # the game's own", s) && !s.hold, "hold off, a comment after it");
    check(read_line("  hold 1", s) && s.hold, "hold on, spaces before it");
    check(read_line("ev 5.5", s) && s.ev == 5.5f, "ev");
    check(!read_line("ev 400", s) && s.ev == 5.5f, "an ev that cannot be meant is not taken");
    check(!read_line("ev nan", s) && s.ev == 5.5f, "nor one that is no number");
    check(read_line("contrast 0", s) && s.contrast == 0.0f, "contrast 0 = not written");
    check(!read_line("contrast -1", s) && !read_line("contrast 9", s) && s.contrast == 0.0f, "contrast out of range");
    check(read_line("grading 1", s) && s.grading, "the game's grading back");
    check(!read_line("# ev 3", s) && !read_line("", s) && !read_line("ev", s) && !read_line("colour 1", s) && s.ev == 5.5f, "comments, empty lines, half lines, other words");
    std::printf("lighttest: %d checks, %d failed\n", checks, fails);
    return fails == 0 ? 0 : 1;
}
