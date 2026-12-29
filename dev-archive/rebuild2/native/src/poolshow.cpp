// poolshow.cpp -- see poolshow.h
#include "poolshow.h"

#include "bridge.h"
#include "gun.h"
#include "jointwriter.h"
#include "paths.h"
#include "poolmake.h"
#include "ready.h"
#include "switches.h"

#include <cmath>
#include <cstdio>
#include <cstring>
#include <filesystem>
#include <map>
#include <string>

namespace vr8::poolshow {

namespace {
using namespace vr8::poolmake;

// the pool's own times (pool.cpp, each measured there)
constexpr float STEADY_S = 3.0f, STEP_EVERY_S = 0.10f, MESH_RETRY_S = 0.5f, MESH_WAIT_S = 10.0f;
constexpr float FILE_LOAD_S = 2.0f, READY_WAIT_S = 3.0f, VALID_EVERY_S = 1.0f, FILE_EVERY_S = 1.0f;
constexpr int REMAKES_MAX = 3;

enum class Stage { NONE, OBJECT, CHECK, READY, FAILED };

struct Model {                 // one model of the game's files and its material, asked for ahead of the first piece
    std::string mesh, mat;
    API::Resource* res = nullptr;
    API::Resource* mat_res = nullptr;
    float asked_at = -1.0f;
    unsigned version = 0;      // +1 whenever the paths change
};
// 0 the tablet's, 1 the backdrop's; then our own two (RE8-224), loose files of this mod: the GM 79's spent shells
constexpr int OWN_FIRST = 2, NUMBERS_MODEL = 4, CARD_MODEL_FIRST = 5;   // 4: the digits on the cards (cardnums.h)
constexpr int OPTIONS_SHEET_MODEL = CARD_MODEL_FIRST + CARDS, OPTIONS_MODEL = OPTIONS_SHEET_MODEL + 1;   // RE8-234: named below, as the card models' places come first
Model g_model[OPTIONS_MODEL + 1] = {{}, {}, {"visceral/gm79_spent_shell.mesh", "visceral/gm79_shell_explosive.mdf2"}, {"visceral/gm79_spent_shell.mesh", "visceral/gm79_shell_flash.mdf2"},
                                     {"visceral/cardnums.mesh", "visceral/cardnums.mdf2"}};
unsigned g_version = 0;        // one counter for all: a stamp never means two things
uint32_t g_card_of[CARDS] = {};   // T3: the weapon whose card stands at CARD_FIRST + i, 0 = still free
int g_card_none = 0;           // log lines about a weapon with no card

struct Piece {
    MO* go = nullptr;
    MO* mesh = nullptr;
    MO* transform = nullptr;
    Stage stage = Stage::NONE;
    unsigned version = 0;      // the model version it was made from
    bool wanted = false, shown = false;
    unsigned wanted_frame = 0, asked_frame = 0;
    Vec3 at{}, scale{1, 1, 1};
    Quat turn{0, 0, 0, 1};
    float tried_since = -1.0f, tried_at = -1000.0f, set_at = -1.0f;
    int remakes = 0, materials = 0;
    PartSet parts;             // the mesh parts drawn, once parts() has set them (a fresh piece draws them all)
    bool parts_set = false;
};
Piece g_piece[PIECES];

std::map<std::string, std::string> g_set;
const std::string g_none;
std::filesystem::file_time_type g_file_time{};
float g_file_at = -1000.0f, g_steady_since = -1.0f, g_step_at = -1000.0f, g_valid_at = -1000.0f;
unsigned g_frame = 1, g_generation = ~0u;
int g_logged = 0;

int g_more[OPTIONS_SHEET - MORE_FIRST] = {};   // the model of each piece from MORE_FIRST on: a card's, 0 = the plain tablet's
int model_of(int piece) { return piece >= OPTIONS_FIRST ? OPTIONS_MODEL : piece == OPTIONS_SHEET ? OPTIONS_SHEET_MODEL : piece >= MORE_FIRST ? g_more[piece - MORE_FIRST] : piece >= NUMBERS_FIRST ? NUMBERS_MODEL : piece >= CARD_FIRST ? CARD_MODEL_FIRST + piece - CARD_FIRST : piece >= PANELS ? OWN_FIRST + piece - PANELS : piece == BACKDROP && !g_model[1].mesh.empty() ? 1 : 0; }

// a changed path: the old pieces are let go by their version, new ones are made on ask
bool set_model(Model& m, const std::string& mesh, const std::string& mat) {
    if (mesh == m.mesh && mat == m.mat) return false;
    m.mesh = mesh; m.mat = mat;
    m.res = m.mat_res = nullptr;   // a resource once asked for is kept by the game; our hold stays (never released, as pool.cpp's)
    m.asked_at = -1.0f;
    m.version = ++g_version;
    return true;
}
// a weapon's card as tablets.txt has it now ("" = none)
std::string card_material(uint32_t weapon) {
    const std::string& name = setting(("card" + std::to_string(weapon)).c_str());
    return name.empty() || setting("cardmesh").empty() ? "" : "visceral/card_" + name + ".mdf2";
}
int first_piece() { return switches::off("tablets") ? (int)PANELS : 0; }   // the switch is the tablets' own

void read_file(float now) {
    if (now - g_file_at < FILE_EVERY_S) return;
    g_file_at = now;
    std::error_code ec;
    const auto path = paths::data(L"tablets.txt");
    const auto t = std::filesystem::last_write_time(path, ec);
    if (ec || t == g_file_time) return;
    g_file_time = t;
    g_set.clear();
    if (FILE* in = _wfopen(path.c_str(), L"r"); in != nullptr) {
        char line[400];
        while (std::fgets(line, sizeof line, in) != nullptr) {
            if (line[0] == '#') continue;
            std::string s = line;
            while (!s.empty() && (s.back() == '\n' || s.back() == '\r' || s.back() == ' ')) s.pop_back();
            const size_t sp = s.find(' ');
            if (sp == std::string::npos || sp == 0) continue;
            g_set[s.substr(0, sp)] = s.substr(s.find_first_not_of(' ', sp));
        }
        std::fclose(in);
    }
    const char* keys[2][2] = {{"mesh", "mat"}, {"backmesh", "backmat"}};
    for (int m = 0; m < 2; ++m) {
        const std::string mesh = setting(keys[m][0]), mat = setting(keys[m][1]) == "none" ? "" : setting(keys[m][1]);
        if (set_model(g_model[m], mesh, mat)) LOGI("%s poolshow: tablets.txt: the %s model is now '%s', material '%s'", TAG, m == 0 ? "tablet's" : "backdrop's", mesh.c_str(), mat.empty() ? "none" : mat.c_str());
    }
    for (int i = 0; i < CARDS; ++i) {
        if (g_card_of[i] == 0) continue;
        const std::string mat = card_material(g_card_of[i]);
        if (mat.empty()) g_card_of[i] = 0;   // its line is gone: the place is free again, the piece goes by its version
        set_model(g_model[CARD_MODEL_FIRST + i], mat.empty() ? "" : setting("cardmesh"), mat);
    }
}

// the model's file asked for ahead of the first piece; true once it has had its time (pool.cpp, FILE_LOAD_S)
bool model_ready(Model& m, float now) {
    if (m.mesh.empty()) return false;
    if (m.res == nullptr && m.asked_at < 0.0f) {
        m.res = API::get()->resource_manager()->create_resource("via.render.MeshResource", m.mesh);
        if (m.res != nullptr) m.res->add_ref();
        if (!m.mat.empty()) {
            m.mat_res = API::get()->resource_manager()->create_resource("via.render.MeshMaterialResource", m.mat);
            if (m.mat_res != nullptr) m.mat_res->add_ref();
        }
        m.asked_at = now;
        LOGI("%s poolshow: asked for the model's file (%s) and its material (%s)", TAG, m.res ? "answered" : "NO ANSWER", m.mat.empty() ? "none named" : m.mat_res ? "answered" : "NO ANSWER");
    }
    return m.res != nullptr && now - m.asked_at >= FILE_LOAD_S;
}

void hide_and_forget(Piece& p) {             // the piece stays in its scene, hidden; our holds back
    if (is_managed(p.go) && valid(p.go)) dyn_ptr(p.go, "set_DrawSelf", {as_arg(false)});
    let_go(p.go, p.mesh);
    const bool w = p.wanted; const unsigned wf = p.wanted_frame;
    p = Piece{};
    p.wanted = w; p.wanted_frame = wf;
}

void step(int i, float now) {
    Piece& p = g_piece[i];
    Model& m = g_model[model_of(i)];
    if (p.stage == Stage::NONE) {
        if (!model_ready(m, now)) return;
        wchar_t name[40];
        swprintf(name, 40, L"visceral_re8_panel_%d", i);
        p.go = make_object(name);
        p.mesh = p.go != nullptr ? make_mesh(p.go) : nullptr;
        if (p.mesh == nullptr) { p.stage = Stage::FAILED; LOGW("%s poolshow: panel %d could not be made: not tried again this run", TAG, i); return; }
        p.transform = dyn_ptr(p.go, "get_Transform");
        p.stage = Stage::OBJECT;
        p.version = m.version;
        p.tried_since = now;
        p.tried_at = -1000.0f;
        return;
    }
    if (p.stage == Stage::CHECK) {
        bool ready = false;
        if (dyn_value(p.mesh, "get_MeshReady", &ready, sizeof ready) && ready) {
            if (m.mat_res != nullptr)
                if (MO* mat = holder_of(m.mat_res, "via.render.MeshMaterialResourceHolder")) dyn_ptr(p.mesh, "set_Material", {(void*)mat});   // ONCE
            dyn_value(p.mesh, "get_MaterialNum", &p.materials, sizeof p.materials);
            // NO per-material switching: a first try of b308 switched single materials off here (via.render.Mesh.setMaterialsEnable) and a
            // piece with ANY material off drew nothing at all; on again did not bring it back [verified-live 2026-12-22, simulator, n=8 pieces]
            if (i >= PANELS && i < CARD_FIRST && gun::now().object != nullptr)   // a round lies in the hand beside the gun: drawn as the gun is
                if (MO* like = component(gun::now().object, "via.render.Mesh")) { copy_settings(like, p.mesh); switch_on(p.go, p.mesh); }   // (in pool.cpp's order)
            p.stage = Stage::READY;
            p.shown = false;
            if (g_logged++ < 60) LOGI("%s poolshow: panel %d is ready (%s, %d material(s)%s)", TAG, i, m.mesh.c_str(), p.materials, p.remakes ? ", made again" : "");
            return;
        }
        if (now - p.set_at < READY_WAIT_S) return;
        if (is_managed(p.go) && valid(p.go)) dyn_ptr(p.go, "destroy", {(void*)p.go});   // never became ready: the one case a piece is destroyed (pool.cpp)
        let_go(p.go, p.mesh);
        p.transform = nullptr;
        p.stage = ++p.remakes > REMAKES_MAX ? Stage::FAILED : Stage::NONE;
        LOGW("%s poolshow: panel %d: its mesh part did not become ready in %.0f s (%s)", TAG, i, READY_WAIT_S, p.stage == Stage::FAILED ? "given up: this model does not load" : "made again");
        return;
    }
    if (p.stage != Stage::OBJECT || now - p.tried_at < MESH_RETRY_S) return;
    p.tried_at = now;
    MO* holder = holder_of(m.res, "via.render.MeshResourceHolder");
    if (holder != nullptr) dyn_ptr(p.mesh, "setMesh", {(void*)holder});
    if (holder == nullptr || dyn_ptr(p.mesh, "getMesh") == nullptr) {
        if (now - p.tried_since > MESH_WAIT_S) { p.stage = Stage::FAILED; LOGW("%s poolshow: panel %d took no mesh in %.0f s: this model does not load", TAG, i, MESH_WAIT_S); }
        return;
    }
    switch_on(p.go, p.mesh);
    p.stage = Stage::CHECK;
    p.set_at = now;
}
} // namespace

const std::string& setting(const char* key) {
    const auto it = g_set.find(key);
    return it != g_set.end() ? it->second : g_none;
}

int numbers(const char* key, float* out, int n) {
    const std::string& s = setting(key);
    const char* p = s.c_str();
    int got = 0;
    while (got < n) { char* e = nullptr; const float v = std::strtof(p, &e); if (e == p || !std::isfinite(v)) break; out[got++] = v; p = e; }
    return got;
}

void frame() {
    ++g_frame;
    const float now = now_s();
    if (g_model[OPTIONS_MODEL].mesh.empty()) {           // RE8-234: loose files of this mod (tools/art/options_pictures.py makes them)
        set_model(g_model[OPTIONS_SHEET_MODEL], "vfx/mesh/mesh_primitive/plane.mesh", "visceral/options_sheet.mdf2");
        set_model(g_model[OPTIONS_MODEL], "visceral/options.mesh", "visceral/options.mdf2");
    }
    const int first = first_piece();
    if (first == 0) read_file(now);
    const auto& player = ready::now();
    if (player.generation != g_generation) { g_generation = player.generation; g_steady_since = -1.0f; g_valid_at = -1000.0f; }
    if (player.player == nullptr) { g_steady_since = -1.0f; return; }
    if (now - g_valid_at >= VALID_EVERY_S) {
        g_valid_at = now;
        int gone = 0;
        for (Piece& p : g_piece)
            if (p.go != nullptr && !valid(p.go)) { let_go(p.go, p.mesh); const bool w = p.wanted; p = Piece{}; p.wanted = w; ++gone; }
        if (gone != 0) LOGI("%s poolshow: %d piece(s) went with their scene: let go, made again when asked for", TAG, gone);
    }
    for (int i = first; i < PIECES; ++i) {
        Piece& p = g_piece[i];
        if (p.stage != Stage::NONE && p.stage != Stage::FAILED && p.version != g_model[model_of(i)].version) { hide_and_forget(p); continue; }
        if (p.stage == Stage::FAILED && p.version != g_model[model_of(i)].version) { p.stage = Stage::NONE; p.remakes = 0; }
        if (p.stage != Stage::READY) continue;
        const bool want = p.asked_frame + 1 >= g_frame;
        if (want != p.shown) {
            p.shown = want;
            dyn_ptr(p.go, "set_DrawSelf", {as_arg(want)});
            if (want) { dyn_ptr(p.mesh, "set_Enabled", {as_arg(true)}); dyn_ptr(p.mesh, "set_DrawDefault", {as_arg(true)}); }
        }
    }
    if (!player.hands_are_players || !bridge::live()) { g_steady_since = -1.0f; return; }
    if (g_steady_since < 0.0f) g_steady_since = now;
    if (now - g_steady_since < STEADY_S || now - g_step_at < STEP_EVERY_S) return;
    g_step_at = now;
    for (int i = first; i < PIECES; ++i) {
        Piece& p = g_piece[i];
        if (p.wanted && p.wanted_frame + 2 >= g_frame && (p.stage == Stage::NONE || p.stage == Stage::OBJECT || p.stage == Stage::CHECK)) {
            if (p.stage == Stage::NONE) p.version = g_model[model_of(i)].version;
            step(i, now);
            return;
        }
    }
}

void want_panels(int first, int count) {
    for (int i = first; i < first + count && i < PIECES; ++i)
        if (i >= 0) { g_piece[i].wanted = true; g_piece[i].wanted_frame = g_frame; }
}

int more(int i, uint32_t weapon) {
    const int c = card(weapon);
    g_more[i] = c >= 0 ? CARD_MODEL_FIRST + c - CARD_FIRST : 0;
    return MORE_FIRST + i;
}

int card(uint32_t weapon) {
    if (weapon == 0) return -1;
    int at = -1;
    for (int i = 0; i < CARDS; ++i) {
        if (g_card_of[i] == weapon) return CARD_FIRST + i;
        if (g_card_of[i] == 0 && at < 0) at = i;
    }
    const std::string mat = card_material(weapon);
    if (mat.empty() || at < 0) {
        static uint32_t told = 0;
        if (told != weapon && g_card_none++ < 20 && !setting("cardmesh").empty()) LOGI("%s poolshow: weapon %u has no card (%s)", TAG, weapon, at < 0 ? "no place left" : "no card line in tablets.txt");
        told = weapon;
        return -1;
    }
    g_card_of[at] = weapon;
    set_model(g_model[CARD_MODEL_FIRST + at], setting("cardmesh"), mat);
    LOGI("%s poolshow: weapon %u gets card %d, %s", TAG, weapon, at, mat.c_str());
    return CARD_FIRST + at;
}

bool panel_ready(int index) { return index >= 0 && index < PIECES && g_piece[index].stage == Stage::READY; }
bool panel_shown(int index) { return panel_ready(index) && g_piece[index].shown; }

void panel(int index, const Vec3& at, const Quat& turn, const Vec3& scale) {
    if (index < 0 || index >= PIECES || !std::isfinite(at.x) || !std::isfinite(turn.w) || !std::isfinite(scale.x)) return;
    Piece& p = g_piece[index];
    p.wanted = true; p.wanted_frame = g_frame;
    p.asked_frame = g_frame;
    p.at = at; p.turn = turn; p.scale = scale;
}

// the way pool.cpp shows a magazine alone; not the material switch that made pieces vanish (step())
void parts(int index, const PartSet& on) {
    if (!panel_ready(index)) return;
    Piece& p = g_piece[index];
    if (p.parts_set && p.parts == on) return;
    for (int i = 0; i < (int)on.size(); ++i)
        if (!p.parts_set || p.parts[i] != on[i]) dyn_ptr(p.mesh, "setPartsEnable", {(void*)(uintptr_t)i, as_arg(on[i])});
    p.parts = on;
    p.parts_set = true;
}

void pose() {
    for (int i = first_piece(); i < PIECES; ++i) {
        Piece& p = g_piece[i];
        if (p.stage != Stage::READY || !p.shown || p.asked_frame + 1 < g_frame || !is_managed(p.transform)) continue;
        jointwriter::ask_transform(jointwriter::Owner::Pool, p.transform, p.at, p.turn, p.scale);
    }
}

std::string state_json() {
    std::string out = ",\"poolshow\":{\"stage\":[";
    int shown = 0;
    for (int i = 0; i < PIECES; ++i) { out += (i ? "," : "") + std::to_string((int)g_piece[i].stage); shown += g_piece[i].shown ? 1 : 0; }
    return out + "],\"shown\":" + std::to_string(shown) + ",\"materials\":" + std::to_string(g_piece[TABLET_FIRST].materials) + "}";
}

} // namespace vr8::poolshow
