// optionsfile.h -- rebuild 2 (2026-12-29, RE8-234): THE SETTINGS FILES as the VR options screen reads and writes them. No game in it
// (native/tests/optionstest.cpp runs it on files of its own).
//
// The screen never talks to a part. It changes ONE NUMBER in the file that part reads again by itself (smooth.txt and steadylight.txt every 2 s,
// rumble.txt within 1 s of a change); everything else in the file, comments and lines of others, stays byte for byte. A line that is missing is added
// at the end; a file that is missing is begun with one comment line. Written whole beside the file under another name and swapped in, so nobody ever
// reads half a file. Only the rows the player changed are written: a hand-made number between two steps of a scale stays as it is.
#pragma once
#include <string>

namespace vr8::options {

// the number behind that word as the parts read it: comments left out, the LAST such line counts; word "" = the number the file begins with
bool number_in(const std::string& text, const char* word, float& value);
std::string with_number(const std::string& text, const char* word, float value);   // the text with that number in it
bool load(const std::wstring& path, std::string& text);                            // no file = true and ""; false = it is there and cannot be read: do not write it
bool store(const std::wstring& path, const std::string& text);                     // false = not written (the old file stands)

} // namespace vr8::options
