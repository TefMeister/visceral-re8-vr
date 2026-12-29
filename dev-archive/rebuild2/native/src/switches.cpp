// switches.cpp -- see switches.h
#include "switches.h"

#include "base.h"
#include "paths.h"

#include <fstream>
#include <set>
#include <string>

namespace vr8::switches {

namespace {
std::set<std::string> g_names;
std::string g_all;
std::set<std::string> g_live;      // off-live.txt (live(), for halving a fault with the game running)
bool g_live_was = false;
void read_once() {
    static bool read = false;
    if (read) return;
    read = true;
    std::ifstream f(paths::data(L"off.txt"));
    std::string word;
    while (f >> word) {
        if (word.empty() || word[0] == '#') continue;
        g_names.insert(word);
        g_all += (g_all.empty() ? "" : " ") + word;
    }
    if (!g_names.empty()) LOGI("%s OFF (off.txt): %s", TAG, g_all.c_str());
}
} // namespace

bool off(const char* part) {
    read_once();
    return g_names.count(part) != 0 || (g_live_was && g_live.count(part) != 0);
}

void live() {
    static float at = -10.0f;
    if (now_s() - at < 1.0f) return;
    at = now_s();
    std::ifstream f(paths::data(L"off-live.txt"));
    if (!f && !g_live_was) return;
    std::set<std::string> now;
    std::string word, said;
    while (f >> word) if (word[0] != '#') { now.insert(word); said += " " + word; }
    if (now == g_live) return;
    g_live = now;
    g_live_was = true;
    LOGI("%s OFF for now (off-live.txt):%s", TAG, said.empty() ? " nothing" : said.c_str());
}

const char* all() {
    read_once();
    return g_all.c_str();
}

} // namespace vr8::switches
