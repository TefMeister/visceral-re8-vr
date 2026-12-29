// optionsfile.cpp -- see optionsfile.h
#define _CRT_SECURE_NO_WARNINGS   // plain C file calls, as the other settings readers
#include "optionsfile.h"

#include <windows.h>

#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>

namespace vr8::options {

namespace {
constexpr const char* BLANK = " \t\r";

struct Found { size_t at = std::string::npos, length = 0; float value = 0.0f; };

// a number that begins at `at` (blanks before it allowed), ending before `end`
bool number_at(const std::string& text, size_t at, size_t end, Found& out) {
    at = text.find_first_not_of(BLANK, at);
    if (at == std::string::npos || at >= end) return false;
    const std::string piece = text.substr(at, end - at);
    char* stop = nullptr;
    const float v = std::strtof(piece.c_str(), &stop);
    if (stop == piece.c_str() || !std::isfinite(v)) return false;
    out = {at, (size_t)(stop - piece.c_str()), v};
    return true;
}

Found find(const std::string& text, const char* word) {
    Found last;
    if (word[0] == 0) {                                   // the file is one bare number (rumble.txt, read by fscanf: line ends are blanks to it)
        const size_t at = text.find_first_not_of(" \t\r\n");
        if (at != std::string::npos) number_at(text, at, text.size(), last);
        return last;
    }
    const size_t n = std::strlen(word);
    for (size_t line = 0; line < text.size();) {
        size_t end = text.find('\n', line);
        if (end == std::string::npos) end = text.size();
        const size_t hash = text.find('#', line);
        const size_t stop = hash < end ? hash : end;      // a comment is not read
        const size_t at = text.find_first_not_of(BLANK, line);
        Found here;
        if (at != std::string::npos && at + n < stop && text.compare(at, n, word) == 0 && std::strchr(BLANK, text[at + n]) != nullptr
            && number_at(text, at + n, stop, here)) last = here;
        line = end + 1;
    }
    return last;
}
} // namespace

bool number_in(const std::string& text, const char* word, float& value) {
    const Found f = find(text, word);
    if (f.at == std::string::npos) return false;
    value = f.value;
    return true;
}

std::string with_number(const std::string& text, const char* word, float value) {
    char num[32];
    std::snprintf(num, sizeof num, "%g", value);
    const Found f = find(text, word);
    std::string out = text;
    if (f.at != std::string::npos) return out.replace(f.at, f.length, num);
    const std::string nl = text.find("\r\n") != std::string::npos ? "\r\n" : "\n";
    if (word[0] == 0) return num + nl + out;
    if (out.empty()) out = "# written by the VR options screen; every line may be changed by hand" + nl;
    if (out.back() != '\n') out += nl;
    return out + word + " " + num + nl;
}

bool load(const std::wstring& path, std::string& text) {
    text.clear();
    FILE* f = _wfopen(path.c_str(), L"rb");
    if (f == nullptr) return GetFileAttributesW(path.c_str()) == INVALID_FILE_ATTRIBUTES && GetLastError() == ERROR_FILE_NOT_FOUND;
    char part[1024];
    for (size_t got; (got = std::fread(part, 1, sizeof part, f)) > 0;) text.append(part, got);
    const bool whole = std::ferror(f) == 0;
    std::fclose(f);
    return whole;
}

bool store(const std::wstring& path, const std::string& text) {
    const std::wstring beside = path + L".new";
    FILE* f = _wfopen(beside.c_str(), L"wb");
    if (f == nullptr) return false;
    const bool whole = std::fwrite(text.data(), 1, text.size(), f) == text.size();
    if (std::fclose(f) != 0 || !whole || !MoveFileExW(beside.c_str(), path.c_str(), MOVEFILE_REPLACE_EXISTING)) {
        DeleteFileW(beside.c_str());
        return false;
    }
    return true;
}

} // namespace vr8::options
