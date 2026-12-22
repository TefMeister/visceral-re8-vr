// pool.cpp -- see pool.h
#include "pool.h"

#include "bridge.h"
#include "gun.h"
#include "jointwriter.h"
#include "paths.h"
#include "ready.h"

#include <cstring>
#include <filesystem>
#include <map>
#include <string>
#include <vector>

namespace vr8::pool {

namespace {
// ---- the named numbers -----------------------------------------------------------------------------------------
constexpr float STEADY_S = 3.0f;             // the player the same object, hands the player's, this long: making may start
constexpr float STEP_EVERY_S = 0.10f;        // one making step at most this often (never a burst of new objects)
constexpr float MESH_RETRY_S = 0.5f;         // a model still loading in the background is asked for again this often
constexpr float MESH_WAIT_S = 10.0f;         // ... for this long, then the next model is tried
// 2026-12-09, WHY THE SPHERES NEVER SHOWED [verified-live 2026-12-09, simulator, tools/sim/probe.py]: a model put on a mesh
// part in the moment its file is first asked for never becomes ready (get_MeshReady stays false for good, also when the
// model is set again later), and a part that is not ready draws nothing. The same model on a part made a few seconds
// later is ready at once. So: the file is asked for FIRST, the model goes on only after FILE_LOAD_S, the part must
// then say it is ready within READY_WAIT_S, and a part that does not is thrown away and made again (REMAKES_MAX times).
constexpr float FILE_LOAD_S = 2.0f;
constexpr float READY_WAIT_S = 3.0f;
constexpr int REMAKES_MAX = 3;
constexpr float VALID_EVERY_S = 1.0f;        // how often the pool asks the game whether its objects still exist
constexpr float SPHERE_HALF_M = 0.030f;      // the test ball's half size by its own box [measured 2026-10-29, b178]
constexpr float BODY_AWAY_M = 100.0f;        // the copy's Body joint this far under the magazine: only the magazine is seen
constexpr int PARTS_MAX = 256;
constexpr int COPIES = 6;                    // second magazines kept at once (one per gun object met in this scene)
constexpr uint32_t RENDER_OUTPUT_ALL = 31u;  // via.render.RenderOutputID.All when the game does not tell
const char* const SPHERE_MESHES[] = {"environment/props/resource/sm0x/sm00_111_testball/sm00_111_testball_00.mesh",
                                     "vfx/mesh/mesh_primitive/sphere_mediumpolygon.mesh"};
// NO MATERIAL ON THE SPHERES (2026-12-09) [verified-live 2026-12-09, simulator, n=3 spheres with, 13 without]: the orange
// and white squares Tefa likes are the game's look for a mesh with NO material. With systems/effect/vfx_default_axis.mdf2
// really applied (get_MaterialNum 1) a ready sphere draws NOTHING; b178's spheres only showed because its set_Material
// never took (its note of 2026-10-30: "get_MaterialNum 0 on a drawn sphere"). So that material is never set.
// THE TEST BALL'S OWN MATERIAL (RE8-114, 2026-12-10, Tefa: the no-material look is see-through, "really hard to see where
// it actually is") [verified-live 2026-12-10, simulator, pictures, n=1 ball]: with its own .mdf2 the test ball draws
// SOLID red and white, lit by the scene, and the hand and gun in front of it hide it. The same .mdf2 on the plain sphere
// model draws nothing, so only model 0 gets it; a material that did not take leaves the old see-through look.
const char* const SPHERE_MATERIAL = "environment/props/resource/sm0x/sm00_111_testball/sm00_111_testball_00.mdf2";
// ONE COLOUR PER PART GROUP (RE8-122, 2026-12-11) [verified-live 2026-12-11, simulator, pictures, n=1 ball]: the test
// ball's material tints by its BaseColor, but only its white half takes the tint (red x blue = dark purple). With the
// engine's plain white texture on its colour map (slot "BaseMetalMap") the whole ball is the tint; Metallic 0 and
// Roughness 0.6 make it an even matte colour that reads in a dark room (metallic it was dark with one bright spot).
const char* const WHITE_TEXTURE = "systems/rendering/NullWhite.tex";
constexpr float MATTE_METALLIC = 0.0f;
constexpr float MATTE_ROUGHNESS = 0.6f;
// red, green, blue per pool::Colour, in its order (Tefa may change any row)
constexpr float COLOURS[(int)Colour::COUNT][3] = {
    {1.00f, 0.45f, 0.00f},   // MOVING: slide, bolt, pump handle: orange
    {0.10f, 0.40f, 1.00f},   // MAG: magazine: blue
    {0.10f, 0.80f, 0.20f},   // FRONT_GRIP: green
    {0.60f, 0.20f, 0.90f},   // DRUM: purple
    {0.00f, 0.80f, 0.80f},   // WELL: where a magazine goes in: cyan
    {1.00f, 0.85f, 0.10f},   // HOLSTER: the pouch and holster spots: yellow
    {0.60f, 0.60f, 0.60f},   // WALL: the hand wall's test shapes: grey
    {1.00f, 0.40f, 0.70f},   // FINGER: the finger shapes (RE8-164 stage 2): pink
};
// 2026-12-18 (RE8-181): the colours as used, COLOURS unless colours.txt says otherwise (read again on a change)
float g_colours[(int)Colour::COUNT][3];
bool g_colours_set = false;
std::filesystem::file_time_type g_colours_time{};
float g_colours_checked = -1000.0f;
constexpr float COLOURS_CHECK_S = 0.5f;
// SOLID AGAINST THE GUN AND HANDS (RE8-114, 2026-12-11) [verified-live 2026-12-11, simulator, Tefa at the monitor: "that
// works great", it rides the gun as one solid thing, nothing on hands, gun or body looks wrong]: the body, both hands
// and the gun are drawn with IgnoreDepth on (over everything), so a ball never covers the parts of them inside it.
// While any ball shows, their IgnoreDepth is switched off; when the last ball goes, each one this switched is put back.
const wchar_t* const DEPTH_OBJECTS[] = {L"pl1000HandR", L"pl1000HandL"};   // the body and the gun come from ready / gun
constexpr int DEPTH_MAX = 8;                 // meshes held at once (body, two hands, a gun or two after a switch)
constexpr float DEPTH_LOOK_EVERY_S = 1.0f;   // while on, the hands are looked up again this often (a swap, a load)
const wchar_t* const FOLDERS[] = {L"ModdedTemporaryObjects", L"Debug", L"Master"};

enum class Stage { NONE, OBJECT, CHECK, READY, FAILED };

struct BallObj {
    MO* go = nullptr;
    MO* mesh = nullptr;
    MO* transform = nullptr;
    Stage stage = Stage::NONE;
    bool wanted = false;           // asked for at least once this run
    bool shown = false;
    unsigned asked_frame = 0;
    unsigned asked_seq = 0;        // 2026-12-20 (F-488): the order of the ask in the run, for pose_late()
    Vec3 centre{};
    float radius = 0.0f;
    Quat turn{0, 0, 0, 1};         // 2026-12-17 (b264): a TUBE is a ball stretched along its own y axis, turned onto the tube's line
    float stretch = 1.0f;          // the y size in radii (1 = a ball)
    int model = 0;                 // which of SPHERE_MESHES is being tried
    float tried_since = -1.0f, tried_at = -1.0f;
    float set_at = -1.0f;          // when the model went on (CHECK: is the part ready yet)
    int remakes = 0;               // how often this sphere was thrown away and made again in this scene
    bool solid = false;            // its own material took (only then can it be coloured)
    Colour colour = Colour::MOVING;   // asked this frame
    float rgb[3]{1, 1, 1};         // 2026-12-18 (RE8-181): the colour asked this frame (its group's or its own)
    float painted_rgb[3]{-1, -1, -1};
    int painted = -1;              // the colour on it now (-1 = none yet)
    int colour_var = -1;           // the material's BaseColor slot
    bool dressed = false;          // plain white and matte (paint())
    int dress_tries = 0;
};
// 2026-12-18 (RE8-179): the fixed slots, then the added zone spheres' slots, grown as they are first asked for
std::vector<BallObj> g_ball(BALLS);

struct Copy {
    MO* gun_object = nullptr;      // the gun this is a copy of (compared only, never called)
    MO* go = nullptr;
    MO* mesh = nullptr;
    MO* transform = nullptr;
    MO* body = nullptr;
    MO* mag = nullptr;
    MO* mag2 = nullptr;
    Vec3 rel2_p{};
    Quat rel2_q{0, 0, 0, 1};
    bool have_rel2 = false;
    Vec3 scale{1, 1, 1};
    Stage stage = Stage::NONE;
    float tried_since = -1.0f, tried_at = -1.0f;
    int look = -1;                 // 1 loaded, 0 empty, -1 not set yet
    bool look_custom = false;
    bool shown = false;
    unsigned asked_frame = 0;
    Vec3 position{};
    Quat rotation{0, 0, 0, 1};
    int rounds = 1, which = 0;     // which: 0 the hand's, 1 the one lying on the floor (floormag.cpp, 2026-12-22)
};
Copy g_copy[COPIES];
unsigned g_copy_wanted_frame = 0, g_floor_wanted_frame = 0;

unsigned g_frame = 1;
unsigned g_seq = 0;            // 2026-12-20 (F-488): every ball()/tube() ask numbered
unsigned g_posed_seq = 0;      // the last ask pose() saw: a later ask this frame is placed by pose_late()
unsigned g_generation = ~0u;
float g_steady_since = -1.0f, g_step_at = -1000.0f, g_valid_at = -1000.0f;
API::Resource* g_sphere_res[2]{};
API::Resource* g_sphere_mat = nullptr;       // the test ball's own material, asked for with model 0's file
API::Resource* g_white = nullptr;            // the plain white texture, asked for with it
float g_sphere_res_at[2]{-1.0f, -1.0f};      // when each model's file was first asked for
int g_logged = 0;

void say(const char* text) { if (g_logged++ < 400) LOGI("%s pool: %s", TAG, text); }

// ---- the game, called ------------------------------------------------------------------------------------------
Call& tf_position() { static Call c("via.Transform", "get_Position", 0); return c; }
Call& tf_local_scale() { static Call c("via.Transform", "get_LocalScale", 0); return c; }
Call& joint_position() { static Call c("via.Joint", "get_Position", 0); return c; }
Call& joint_rotation() { static Call c("via.Joint", "get_Rotation", 0); return c; }

Quat qmul(Quat a, Quat b) {
    return {a.w * b.x + a.x * b.w + a.y * b.z - a.z * b.y, a.w * b.y - a.x * b.z + a.y * b.w + a.z * b.x,
            a.w * b.z + a.x * b.y - a.y * b.x + a.z * b.w, a.w * b.w - a.x * b.x - a.y * b.y - a.z * b.z};
}
Quat qnorm(Quat q) {
    const float n = std::sqrt(q.x * q.x + q.y * q.y + q.z * q.z + q.w * q.w);
    return n > 1e-6f ? Quat{q.x / n, q.y / n, q.z / n, q.w / n} : Quat{0, 0, 0, 1};
}

void* as_arg(bool b) { return (void*)(uintptr_t)(b ? 1 : 0); }
// a method called straight (a static one, or one met by listing a type's methods): the arguments as a named list
auto invoke(API::Method* m, MO* self, std::vector<void*> args) { return m->invoke(self, args); }

bool valid(MO* go) {
    if (!is_managed(go)) return false;
    bool v = false;
    return dyn_value(go, "get_Valid", &v, sizeof v) && v;
}

MO* current_scene() {
    static Call current("via.SceneManager", "get_CurrentScene", 0);
    return current.ptr(API::get()->get_native_singleton("via.SceneManager"));
}

// a new, empty object in the scene's folder for made things; held by ONE add_ref (released in let_go)
MO* make_object(const wchar_t* name) {
    static API::Method* create_in = API::get()->tdb()->find_method("via.GameObject", "create(System.String, via.Folder)");
    static API::Method* create = API::get()->tdb()->find_method("via.GameObject", "create(System.String)");
    static Call find_folder("via.Scene", "findFolder", 1);
    MO* text = managed_string(name);
    if (text == nullptr || (create == nullptr && create_in == nullptr)) return nullptr;
    MO* folder = nullptr;
    MO* scene = current_scene();
    for (const wchar_t* f : FOLDERS)
        if (folder == nullptr && scene != nullptr) folder = find_folder.ptr(scene, {(void*)managed_string(f)});
    MO* go = nullptr;
    if (folder != nullptr && create_in != nullptr) {
        auto r = invoke(create_in, nullptr, {(void*)text, (void*)folder});
        if (!r.exception_thrown) go = (MO*)r.ptr;
    }
    if (go == nullptr && create != nullptr) {
        auto r = invoke(create, nullptr, {(void*)text});
        if (!r.exception_thrown) go = (MO*)r.ptr;
    }
    if (!is_managed(go)) return nullptr;
    go->add_ref();
    dyn_ptr(go, ".ctor");                       // as b178's scripts and Andyalpa's holster visuals did
    return go;
}

MO* make_mesh(MO* go) {
    static Call create_component("via.GameObject", "createComponent(System.Type)", 1);
    auto* type = API::get()->typeof("via.render.Mesh");
    MO* mesh = type != nullptr ? create_component.ptr(go, {(void*)type}) : nullptr;
    if (!is_managed(mesh)) return nullptr;
    mesh->add_ref();
    dyn_ptr(mesh, ".ctor");
    return mesh;
}

MO* holder_of(API::Resource* res, const char* holder_type) {
    if (res == nullptr) return nullptr;
    auto* h = (MO*)API::get()->sdk()->resource->create_holder((REFrameworkResourceHandle)res, holder_type);
    if (!is_managed(h)) return nullptr;
    h->add_ref();
    return h;
}

uint32_t render_output_all() {
    static uint32_t id = 0;
    if (id != 0) return id;
    id = RENDER_OUTPUT_ALL;
    if (auto* td = API::get()->tdb()->find_type("via.render.RenderOutputID"))
        if (auto* f = td->find_field("All"))
            if (void* d = f->get_data_raw(nullptr, false)) { uint32_t v = 0; std::memcpy(&v, d, sizeof v); if (v != 0 && v < 0x10000u) id = v; }
    return id;
}

// a mesh made by us draws only once enabled, set to draw by default and sent to every render output (b178)
void switch_on(MO* go, MO* mesh) {
    dyn_ptr(mesh, "set_Enabled", {as_arg(true)});
    dyn_ptr(mesh, "set_DrawDefault", {as_arg(true)});
    dyn_ptr(mesh, "set_RenderOutputID", {(void*)(uintptr_t)render_output_all()});
    dyn_ptr(mesh, "set_DrawShadowCast", {as_arg(false)});
    dyn_ptr(mesh, "set_IgnoreDepth", {as_arg(false)});   // (b178's zone spheres set it so)
    dyn_ptr(go, "set_UpdateSelf", {as_arg(true)});
    dyn_ptr(go, "set_DrawSelf", {as_arg(false)});      // hidden until a part asks for it
}

void let_go(MO*& go, MO*& mesh) {              // rule 7: our two holds back, nothing else touched
    if (is_managed(mesh)) mesh->release();
    if (is_managed(go)) go->release();
    go = mesh = nullptr;
}

// the model's file, asked for ahead of the first sphere (see FILE_LOAD_S); true once model `m` has had its time
bool sphere_files_ready(int m, float now) {
    if (g_sphere_res[m] == nullptr) {
        g_sphere_res[m] = API::get()->resource_manager()->create_resource("via.render.MeshResource", SPHERE_MESHES[m]);
        if (g_sphere_res[m] != nullptr) g_sphere_res[m]->add_ref();
        g_sphere_res_at[m] = now;
        if (m == 0 && g_sphere_mat == nullptr) {
            g_sphere_mat = API::get()->resource_manager()->create_resource("via.render.MeshMaterialResource", SPHERE_MATERIAL);
            if (g_sphere_mat != nullptr) g_sphere_mat->add_ref();
            g_white = API::get()->resource_manager()->create_resource("via.render.TextureResource", WHITE_TEXTURE);
            if (g_white != nullptr) g_white->add_ref();
        }
    }
    return now - g_sphere_res_at[m] >= FILE_LOAD_S;
}

// ---- the colours (RE8-122) ---------------------------------------------------------------------------------------
// the slot named `want` among the material's textures or its variables; -1 = none
int material_slot(MO* mesh, bool texture, const char* want) {
    uint32_t n = 0;
    if (!dyn_value(mesh, texture ? "getMaterialTextureNum" : "getMaterialVariableNum", &n, sizeof n, {(void*)0})) return -1;
    for (uint32_t i = 0; i < n && i < 64; ++i)
        if (read_string(dyn_ptr(mesh, texture ? "getMaterialTextureName" : "getMaterialVariableName", {(void*)0, (void*)(uintptr_t)i})) == want)
            return (int)i;
    return -1;
}
void set_material_float(MO* mesh, int var, float v) {
    static API::Method* m = API::get()->tdb()->find_method("via.render.Mesh", "setMaterialFloat");
    if (m != nullptr && var >= 0) m->call<void>(API::get()->get_vm_context(), mesh, (uint32_t)0, (uint32_t)var, v);
}
void set_material_float4(MO* mesh, int var, const float* rgba) {   // via.Float4 by pointer (the x64 ABI, as Call::set_value)
    static API::Method* m = API::get()->tdb()->find_method("via.render.Mesh", "setMaterialFloat4");
    if (m != nullptr && var >= 0) m->call<void>(API::get()->get_vm_context(), mesh, (uint32_t)0, (uint32_t)var, (void*)rgba);
}

// colours.txt: one "r g b" line a group (0..1); a missing or broken line keeps that group's built-in colour
void read_colours(float now) {
    if (!g_colours_set) { std::memcpy(g_colours, COLOURS, sizeof g_colours); g_colours_set = true; }
    if (now - g_colours_checked < COLOURS_CHECK_S) return;
    g_colours_checked = now;
    std::error_code ec;
    const auto path = paths::data(L"colours.txt");
    const auto t = std::filesystem::last_write_time(path, ec);
    if (ec || t == g_colours_time) return;
    g_colours_time = t;
    std::memcpy(g_colours, COLOURS, sizeof g_colours);
    int read = 0;
    if (FILE* in = _wfopen(path.c_str(), L"r"); in != nullptr) {
        char line[160];
        for (int k = 0; k < (int)Colour::COUNT && std::fgets(line, sizeof line, in) != nullptr; ++k) {   // a line a group; "# ..." after it is a note
            float c[3];
            if (std::sscanf(line, "%f %f %f", &c[0], &c[1], &c[2]) != 3) continue;
            for (int j = 0; j < 3; ++j) g_colours[k][j] = std::isfinite(c[j]) ? std::fmin(1.0f, std::fmax(0.0f, c[j])) : COLOURS[k][j];
            ++read;
        }
        std::fclose(in);
    }
    LOGI("%s pool: colours.txt read: %d of %d group colours", TAG, read, (int)Colour::COUNT);
}

// the asked colour onto a solid sphere: the first time plain white and matte, then only when its colour changes
void paint(BallObj& b, int i) {
    if (!b.solid || (b.painted >= 0 && b.painted_rgb[0] == b.rgb[0] && b.painted_rgb[1] == b.rgb[1] && b.painted_rgb[2] == b.rgb[2])) return;
    if (!b.dressed) {
        if (b.dress_tries > 20) return;
        b.colour_var = material_slot(b.mesh, false, "BaseColor");
        if (b.colour_var < 0) {
            if (++b.dress_tries == 21) LOGW("%s pool: sphere %d: its material has no BaseColor: it keeps its red and white", TAG, i);
            return;
        }
        const int tex = material_slot(b.mesh, true, "BaseMetalMap");
        MO* white = tex >= 0 ? holder_of(g_white, "via.render.TextureResourceHolder") : nullptr;   // one hold per sphere, kept
        if (white != nullptr) dyn_ptr(b.mesh, "setMaterialTexture", {(void*)0, (void*)(uintptr_t)tex, (void*)white});
        set_material_float(b.mesh, material_slot(b.mesh, false, "Metallic"), MATTE_METALLIC);
        set_material_float(b.mesh, material_slot(b.mesh, false, "Roughness"), MATTE_ROUGHNESS);
        b.dressed = true;
        if (i == 0 || g_logged < 40) LOGI("%s pool: sphere %d: plain matte (%s)", TAG, i, white ? "white colour map on" : "NO white colour map: only its white half takes a colour");
    }
    const float* c = b.rgb;
    const float rgba[4] = {c[0], c[1], c[2], 1.0f};
    for (int j = 0; j < 3; ++j) b.painted_rgb[j] = c[j];
    set_material_float4(b.mesh, b.colour_var, rgba);
    float back[4]{};
    const bool read = dyn_value(b.mesh, "getMaterialFloat4", back, sizeof back, {(void*)0, (void*)(uintptr_t)b.colour_var});
    b.painted = (int)b.colour;
    if (g_logged < 80) say((std::string("sphere ") + std::to_string(i) + " coloured as group " + std::to_string((int)b.colour) +
                            (read && std::fabs(back[0] - rgba[0]) < 0.01f && std::fabs(back[2] - rgba[2]) < 0.01f ? " (read back: the same)" : " (READ BACK DIFFERS)")).c_str());
}

// ---- solid against the gun and hands (RE8-114) -----------------------------------------------------------------
struct Depth { MO* mesh = nullptr; MO* owner = nullptr; };
Depth g_depth[DEPTH_MAX];
int g_depth_n = 0;
bool g_depth_on = false;
float g_depth_look_at = -1000.0f;
int g_depth_back_seen = 0;
MO* g_depth_hands[2]{};

MO* find_object(const wchar_t* name) {
    static Call find("via.Scene", "findGameObject(System.String)", 1);
    MO* scene = current_scene();
    MO* go = scene != nullptr ? find.ptr(scene, {(void*)managed_string(name)}) : nullptr;
    return is_managed(go) ? go : nullptr;
}

// one object drawn over everything (IgnoreDepth on) is drawn in the world from now on, and remembered to be put back
void depth_take(MO* go, const char* what) {
    MO* mesh = go != nullptr && valid(go) ? component(go, "via.render.Mesh") : nullptr;
    bool on = false;
    if (mesh == nullptr || !dyn_value(mesh, "get_IgnoreDepth", &on, sizeof on) || !on) return;   // already in the world
    int k = 0;
    while (k < g_depth_n && g_depth[k].mesh != mesh) ++k;
    if (k == g_depth_n && g_depth_n >= DEPTH_MAX) return;   // no room to remember it: left as the game has it
    dyn_ptr(mesh, "set_IgnoreDepth", {as_arg(false)});
    bool after = true;
    dyn_value(mesh, "get_IgnoreDepth", &after, sizeof after);
    if (k == g_depth_n) {
        mesh->add_ref();
        go->add_ref();
        g_depth[g_depth_n++] = {mesh, go};
        LOGI("%s pool: solid: %s is drawn in the world while a sphere shows (over everything: yes -> %s)", TAG, what, after ? "STILL YES" : "no");
    } else if (++g_depth_back_seen <= 5) {
        LOGI("%s pool: solid: the game drew %s over everything again: back in the world (%s)", TAG, what, after ? "STILL OVER" : "taken");
    }
}

void depth_frame(bool any, float now) {
    if (any) {
        if (!g_depth_on) { g_depth_on = true; g_depth_look_at = -1000.0f; g_depth_back_seen = 0; }
        if (now - g_depth_look_at >= DEPTH_LOOK_EVERY_S) {
            g_depth_look_at = now;
            for (int h = 0; h < 2; ++h) g_depth_hands[h] = find_object(DEPTH_OBJECTS[h]);
        }
        depth_take(ready::now().player, "the body");
        depth_take(gun::now().object, "the gun");
        depth_take(g_depth_hands[0], "the right hand");
        depth_take(g_depth_hands[1], "the left hand");
        return;
    }
    if (!g_depth_on) return;
    g_depth_on = false;
    g_depth_hands[0] = g_depth_hands[1] = nullptr;
    int back = 0, gone = 0, refused = 0;
    for (int k = 0; k < g_depth_n; ++k) {
        Depth& d = g_depth[k];
        if (valid(d.owner)) {
            dyn_ptr(d.mesh, "set_IgnoreDepth", {as_arg(true)});
            bool after = false;
            dyn_value(d.mesh, "get_IgnoreDepth", &after, sizeof after);
            after ? ++back : ++refused;
        } else {
            ++gone;
        }
        if (is_managed(d.mesh)) d.mesh->release();
        if (is_managed(d.owner)) d.owner->release();
        d = Depth{};
    }
    g_depth_n = 0;
    LOGI("%s pool: solid: the last sphere went: %d put back over everything (read back)%s%s", TAG, back,
         gone ? ", some went with their scene" : "", refused ? ", SOME DID NOT TAKE" : "");
}

// a sphere whose part never became ready: destroyed (the game's own call), our holds back, made again from nothing
void throw_away(BallObj& b) {
    if (is_managed(b.go) && valid(b.go)) dyn_ptr(b.go, "destroy", {(void*)b.go});
    let_go(b.go, b.mesh);
    b.transform = nullptr;
    b.shown = false;
}

// ---- a sphere, one step at a time ------------------------------------------------------------------------------
void step_ball(int i, float now) {
    BallObj& b = g_ball[i];
    if (b.stage == Stage::NONE) {
        if (b.model >= 2) { b.stage = Stage::FAILED; LOGW("%s pool: sphere %d: no sphere model would load; it stays hidden", TAG, i); return; }
        if (!sphere_files_ready(b.model, now)) return;                            // the files first, the object after
        wchar_t name[40];
        swprintf(name, 40, L"visceral_re8_ball_%d", i);
        b.go = make_object(name);
        b.mesh = b.go != nullptr ? make_mesh(b.go) : nullptr;
        if (b.mesh == nullptr) {
            LOGW("%s pool: sphere %d could not be made (object %s, mesh part %s): not tried again this run", TAG, i,
                 b.go ? "made" : "NOT made", "NOT made");
            b.stage = Stage::FAILED;
            return;
        }
        b.transform = dyn_ptr(b.go, "get_Transform");
        b.stage = Stage::OBJECT;
        b.tried_since = now;
        b.tried_at = -1000.0f;
        if (i == 0 || g_logged < 40) LOGI("%s pool: sphere %d: its object and mesh part are made", TAG, i);
        return;
    }
    if (b.stage == Stage::CHECK) {                                                // the model is on: is the part ready?
        bool ready = false;
        if (dyn_value(b.mesh, "get_MeshReady", &ready, sizeof ready) && ready) {
            b.stage = Stage::READY;
            b.shown = false;
            int mats = 0;
            if (b.model == 0) {                                                   // solid: the ball's own material (RE8-114)
                MO* mat = holder_of(g_sphere_mat, "via.render.MeshMaterialResourceHolder");
                if (mat != nullptr) dyn_ptr(b.mesh, "set_Material", {(void*)mat});
                dyn_value(b.mesh, "get_MaterialNum", &mats, sizeof mats);
            }
            b.solid = mats > 0;
            b.dressed = false;
            b.dress_tries = 0;
            b.painted = -1;
            if (i == 0 || g_logged < 40) LOGI("%s pool: sphere %d: %s", TAG, i, mats > 0 ? "solid (its own material is on)" : "see-through (no material)");
            if (i == 0 || g_logged < 40) LOGI("%s pool: sphere %d is ready (%s%s)", TAG, i, SPHERE_MESHES[b.model], b.remakes ? ", made again" : "");
            return;
        }
        if (now - b.set_at < READY_WAIT_S) return;
        throw_away(b);
        ++b.remakes;
        if (b.remakes > REMAKES_MAX) { ++b.model; b.remakes = 0; }
        b.stage = Stage::NONE;
        LOGW("%s pool: sphere %d: its mesh part did not become ready in %.0f s; thrown away, made again (try %d, model %d)", TAG, i,
             READY_WAIT_S, b.remakes, b.model);
        return;
    }
    if (b.stage != Stage::OBJECT || now - b.tried_at < MESH_RETRY_S) return;
    b.tried_at = now;
    MO* holder = holder_of(g_sphere_res[b.model], "via.render.MeshResourceHolder");   // each sphere its own holder (b178, 2026-11-14)
    if (holder != nullptr) dyn_ptr(b.mesh, "setMesh", {(void*)holder});
    if (holder == nullptr || dyn_ptr(b.mesh, "getMesh") == nullptr) {
        if (now - b.tried_since > MESH_WAIT_S) { throw_away(b); ++b.model; b.remakes = 0; b.stage = Stage::NONE; }
        return;                                                                   // no holder: asked again later
    }
    switch_on(b.go, b.mesh);                                                      // no material: see the top
    // The finger shapes and the added zone spheres on the hands: until b285 drawn over everything (b260, Tefa then: "a colour
    // that sits on top of the skin"). 2026-12-22 (RE8-218, Tefa: "solid, but tucked in"): drawn IN THE WORLD like the gun's
    // shapes, so only what stands out of skin, cloth and gun shows. shapes_on_top.txt in the data folder = the old look.
    if (i >= FINGER_FIRST && i < GUN_FIRST) {   // the finger shapes and (RE8-179) the added zone spheres on the hands
        std::error_code ec; const bool on_top = std::filesystem::exists(paths::data(L"shapes_on_top.txt"), ec);
        if (on_top) dyn_ptr(b.mesh, "set_IgnoreDepth", {as_arg(true)});
        bool over = false;
        dyn_value(b.mesh, "get_IgnoreDepth", &over, sizeof over);
        if (i == FINGER_FIRST) LOGI("%s pool: the finger shapes are drawn %s (over everything, read back: %s)", TAG, on_top ? "ON TOP (shapes_on_top.txt)" : "in the world, tucked in", over ? "yes" : "no");
    }
    b.stage = Stage::CHECK;
    b.set_at = now;
}

// ---- the second magazine ---------------------------------------------------------------------------------------
// the gun's own plain drawing settings (true / false, whole numbers) onto the copy, once: its layer, outputs and
// draw flags (b178, 2026-11-14: a copy with a fresh mesh part drew in the world, so the hand showed through it)
void copy_settings(MO* from, MO* to) {
    auto* td = API::get()->tdb()->find_type("via.render.Mesh");
    if (td == nullptr || !is_managed(from) || !is_managed(to)) return;
    std::string changed;
    for (API::Method* m : td->get_methods()) {
        const char* raw = m != nullptr ? m->get_name() : nullptr;
        if (raw == nullptr || std::strncmp(raw, "get_", 4) != 0 || m->get_num_params() != 0) continue;
        const std::string prop = raw + 4;
        if (prop == "Mesh" || prop == "Material" || prop == "Enabled" || prop == "PartsEnable" || prop == "GameObject" ||
            prop == "Owner" || prop == "Transform" || prop == "Valid") continue;
        auto* rt = m->get_return_type();
        const std::string rn = rt != nullptr ? rt->get_full_name() : "";
        size_t size = 0;
        if (rn == "System.Boolean" || rn == "System.Byte") size = 1;
        else if (rn == "System.Int32" || rn == "System.UInt32" || (rt != nullptr && rt->is_enum())) size = 4;
        if (size == 0) continue;
        auto* setter = td->find_method("set_" + prop);
        if (setter == nullptr || setter->get_num_params() != 1) continue;
        auto a = invoke(m, from, {});
        auto b = invoke(m, to, {});
        if (a.exception_thrown || b.exception_thrown) continue;
        uint32_t va = 0, vb = 0;
        std::memcpy(&va, a.bytes.data(), size);
        std::memcpy(&vb, b.bytes.data(), size);
        if (va == vb) continue;
        auto r = invoke(setter, to, {(void*)(uintptr_t)va});
        if (r.exception_thrown) continue;
        char buf[96];
        std::snprintf(buf, sizeof buf, "%s%s %u -> %u", changed.empty() ? "" : ", ", prop.c_str(), vb, va);
        changed += buf;
    }
    LOGI("%s pool: the gun's drawing settings copied onto the second magazine: %s", TAG, changed.empty() ? "none differed" : changed.c_str());
}

int int_field(MO* o, const char* name, int fallback) {
    const auto* p = (const int*)field_data(o, name);
    return p != nullptr ? *p : fallback;
}

// only the magazine's own mesh parts show on the copy; the parts that vanish with an empty magazine only while it
// holds rounds (b178 mag2.lua set_look; the LEMI names its magazine part: 1)
void set_look(Copy& c, int rounds) {
    const auto& g = gun::now();
    const int look = rounds > 0 ? 1 : 0;
    if (c.look == look && c.look_custom == g.custom_mag) return;
    MO* gun_mesh = component(g.object, "via.render.Mesh");
    if (g.core == nullptr || gun_mesh == nullptr || g.object != c.gun_object) return;
    c.look = look;
    c.look_custom = g.custom_mag;
    // RE8-207 (2026-12-19): a single-round gun's copy is its shell: the part that holds it (old build's measure, 2026-11-11:
    // the W870's shell alone is part 50; the M1897 has none of its own, part 0 is the whole gun, the Body far away hides the rest)
    if (g.kind != nullptr && g.kind->reload == gun::Reload::ROUND) {
        const int sp = std::string(g.kind->id).rfind("ri3021", 0) == 0 || std::string(g.kind->id).rfind("ri3085", 0) == 0 ? 50 : 0;
        for (int i = 0; i < PARTS_MAX; ++i) dyn_ptr(c.mesh, "setPartsEnable", {(void*)(uintptr_t)i, as_arg(i == sp)});
        c.look = look; c.look_custom = g.custom_mag;
        LOGI("%s pool: the shell copy shows mesh part %d", TAG, sp);
        return;
    }
    const int part = int_field(g.core, g.custom_mag ? "NormalMagazinePartsNoCustomized" : "NormalMagazinePartsNo", -1);
    const int second = int_field(g.core, g.custom_mag ? "SecondMagazinePartsNoCustomized" : "SecondMagazinePartsNo", -1);
    bool on[PARTS_MAX]{};
    auto gun_shows = [&](int i) { bool e = false; return dyn_value(gun_mesh, "getPartsEnable", &e, sizeof e, {(void*)(uintptr_t)i}) && e; };
    if (part < 0) { for (int i = 0; i < PARTS_MAX; ++i) on[i] = gun_shows(i); }
    else {
        if (part < PARTS_MAX) on[part] = true;
        if (second >= 0 && second < PARTS_MAX) on[second] = gun_shows(second);
    }
    int vanish_n = 0;
    const auto* vanish_on = (const bool*)field_data(g.core, "IsEnableVanishEmptyPartsDisp");
    if (vanish_on != nullptr && *vanish_on) {
        MO* list = field_obj(g.core, "switchVanishEmptyPartsDisp");
        int n = 0;
        if (list != nullptr && dyn_value(list, "get_Count", &n, sizeof n))
            for (int i = 0; i < n && i < 32; ++i) {
                int p = -1;
                if (dyn_value(list, "get_Item", &p, sizeof p, {(void*)(intptr_t)i}) && p >= 0 && p < PARTS_MAX) { on[p] = look == 1; ++vanish_n; }
            }
    }
    for (int i = 0; i < PARTS_MAX; ++i) dyn_ptr(c.mesh, "setPartsEnable", {(void*)(uintptr_t)i, as_arg(on[i])});
    LOGI("%s pool: the second magazine looks %s (magazine part %d, second %d, %d part(s) that vanish when empty, %s magazine)", TAG,
         look == 1 ? "loaded" : "empty", part, second, vanish_n, g.custom_mag ? "the high-capacity" : "the normal");
}

Copy* copy_for(MO* gun_object, int which = 0) {
    for (Copy& c : g_copy) if (c.gun_object == gun_object && c.which == which && c.stage != Stage::NONE) return &c;
    return nullptr;
}

void step_copy(float now) {
    const auto& g = gun::now();
    const bool round_gun = g.kind != nullptr && g.kind->reload == gun::Reload::ROUND;   // RE8-207: the shell, not a magazine
    if (g.object == nullptr || g.kind == nullptr || (g.magazine == nullptr && !round_gun) || std::max(g_copy_wanted_frame, g_floor_wanted_frame) + 2 < g_frame) return;
    Copy* c = copy_for(g.object);
    const int which = c != nullptr && c->stage != Stage::OBJECT && g_floor_wanted_frame + 2 >= g_frame ? 1 : 0;   // the hand's first
    if (which == 1) c = copy_for(g.object, 1);
    if (c == nullptr) {
        for (Copy& k : g_copy) if (c == nullptr && k.stage == Stage::NONE) c = &k;
        if (c == nullptr) { static bool told = false; if (!told) { told = true; say("no room for one more second magazine (three guns have one in this scene)"); } return; }
        *c = Copy{};
        c->gun_object = g.object; c->which = which;
        c->go = make_object(L"visceral_re8_second_magazine");
        c->mesh = c->go != nullptr ? make_mesh(c->go) : nullptr;
        if (c->mesh == nullptr) { c->stage = Stage::FAILED; LOGW("%s pool: the second magazine's object could not be made for the %s", TAG, g.kind->name); return; }
        c->transform = dyn_ptr(c->go, "get_Transform");
        c->stage = Stage::OBJECT;
        c->tried_since = now;
        c->tried_at = -1000.0f;
        LOGI("%s pool: the second magazine of the %s: its object and mesh part are made", TAG, g.kind->name);
        return;
    }
    if (c->stage != Stage::OBJECT || now - c->tried_at < MESH_RETRY_S) return;
    c->tried_at = now;
    MO* gun_mesh = component(g.object, "via.render.Mesh");
    MO* res = gun_mesh != nullptr ? dyn_ptr(gun_mesh, "getMesh") : nullptr;
    if (res != nullptr) dyn_ptr(c->mesh, "setMesh", {(void*)res});
    if (res == nullptr || dyn_ptr(c->mesh, "getMesh") == nullptr) {
        if (now - c->tried_since > MESH_WAIT_S) { c->stage = Stage::FAILED; LOGW("%s pool: the second magazine took no mesh (the gun's mesh part %s): no second magazine for this gun", TAG, gun_mesh ? "found" : "NOT found"); }
        return;
    }
    if (MO* mat = dyn_ptr(gun_mesh, "get_Material")) dyn_ptr(c->mesh, "set_Material", {(void*)mat});   // ONCE
    copy_settings(gun_mesh, c->mesh);
    switch_on(c->go, c->mesh);
    if (!tf_local_scale().value(g.transform, &c->scale, sizeof c->scale) || !(c->scale.x > 0.01f)) c->scale = Vec3{1, 1, 1};
    c->body = jointwriter::joint_by_name(c->transform, L"Body");
    c->mag = round_gun ? nullptr : jointwriter::joint_by_name(c->transform, L"Magazine");   // RE8-207: a shell rides "Bullet" (the W870's: "ShotgunCartridge_FK_0")
    if (round_gun) for (const wchar_t* n : gun::SHELL_JOINTS) if ((c->mag = jointwriter::joint_by_name(c->transform, n)) != nullptr) break;
    c->mag2 = jointwriter::joint_by_name(c->transform, L"Magazine_second");
    if (c->mag == nullptr) { c->stage = Stage::FAILED; LOGW("%s pool: the copy has no %s joint: no second %s for the %s", TAG, round_gun ? "shell" : "Magazine", round_gun ? "shell" : "magazine", g.kind->name); return; }
    Vec3 p1{}, p2{};
    Quat q1{}, q2{};
    if (c->mag2 != nullptr && joint_position().value(c->mag, &p1, sizeof p1) && joint_rotation().value(c->mag, &q1, sizeof q1) &&
        joint_position().value(c->mag2, &p2, sizeof p2) && joint_rotation().value(c->mag2, &q2, sizeof q2)) {
        const Quat inv = conjugate(qnorm(q1));
        c->rel2_p = rotate(inv, p2 - p1);
        c->rel2_q = qnorm(qmul(inv, qnorm(q2)));
        c->have_rel2 = std::isfinite(c->rel2_p.x) && std::isfinite(c->rel2_q.w);
    }
    c->stage = Stage::READY;
    LOGI("%s pool: the second magazine of the %s is ready (Body joint %s, Magazine_second %s, size %.2f)", TAG, g.kind->name,
         c->body ? "found, kept out of sight" : "NOT FOUND (the gun's body may show)", c->have_rel2 ? "rides along" : "none", c->scale.x);
}

void check_valid(float now) {
    if (now - g_valid_at < VALID_EVERY_S) return;
    g_valid_at = now;
    int gone = 0;
    for (BallObj& b : g_ball)
        if (b.go != nullptr && !valid(b.go)) { let_go(b.go, b.mesh); const bool w = b.wanted; b = BallObj{}; b.wanted = w; ++gone; }
    for (Copy& c : g_copy)
        if (c.go != nullptr && !valid(c.go)) { let_go(c.go, c.mesh); c = Copy{}; ++gone; }
    if (gone != 0) LOGI("%s pool: %d object(s) went with their scene: let go, made again when asked for", TAG, gone);
}
} // namespace

void frame() {
    ++g_frame;
    const auto& player = ready::now();
    const float now = now_s();
    read_colours(now);
    if (player.generation != g_generation) { g_generation = player.generation; g_steady_since = -1.0f; g_valid_at = -1000.0f; }
    if (player.player == nullptr) { g_steady_since = -1.0f; return; }
    check_valid(now);
    // show / hide by what was asked during the last frame
    bool any_shown = false;
    for (int i = 0; i < (int)g_ball.size(); ++i) {
        BallObj& b = g_ball[i];
        if (b.stage != Stage::READY) continue;
        const bool want = b.asked_frame + 1 >= g_frame;
        // shown and hidden by its drawing switch, the mesh switched on again each time it shows. (b212's "made active as
        // well" did nothing: this game's objects have no setActive, the log said so; the real cause is at FILE_LOAD_S.)
        if (want != b.shown) {
            b.shown = want;
            dyn_ptr(b.go, "set_DrawSelf", {as_arg(want)});
            if (want) { dyn_ptr(b.mesh, "set_Enabled", {as_arg(true)}); dyn_ptr(b.mesh, "set_DrawDefault", {as_arg(true)}); }
        }
        if (b.shown) { paint(b, i); any_shown = true; }
    }
    depth_frame(any_shown, now);
    for (Copy& c : g_copy) {
        if (c.stage != Stage::READY) continue;
        const bool mine = c.gun_object == gun::now().object, want = c.asked_frame + 1 >= g_frame && (mine || c.which == 1);
        if (want && mine) set_look(c, c.rounds);
        if (want != c.shown) { c.shown = want; dyn_ptr(c.go, "set_DrawSelf", {as_arg(want)}); }
    }
    // the making: only in steady play, one step at a time
    if (!player.hands_are_players || !bridge::live()) { g_steady_since = -1.0f; return; }
    if (g_steady_since < 0.0f) g_steady_since = now;
    if (now - g_steady_since < STEADY_S || now - g_step_at < STEP_EVERY_S) return;
    g_step_at = now;
    for (int i = 0; i < (int)g_ball.size(); ++i) {
        BallObj& b = g_ball[i];
        if (b.wanted && (b.stage == Stage::NONE || b.stage == Stage::OBJECT || b.stage == Stage::CHECK)) { step_ball(i, now); return; }
    }
    step_copy(now);
}

void ball(int index, const Vec3& centre, float radius_m, Colour colour) {
    if (index < 0 || index >= BALLS_MAX || !std::isfinite(centre.x) || !(radius_m > 0.0f)) return;
    if (index >= (int)g_ball.size()) g_ball.resize(index + 1);   // RE8-179: a slot past the fixed ones, asked for the first time
    BallObj& b = g_ball[index];
    b.wanted = true;
    if ((int)colour >= 0 && colour < Colour::COUNT) b.colour = colour;
    if (!g_colours_set) { std::memcpy(g_colours, COLOURS, sizeof g_colours); g_colours_set = true; }
    for (int j = 0; j < 3; ++j) b.rgb[j] = g_colours[(int)b.colour][j];
    b.asked_frame = g_frame;
    b.asked_seq = ++g_seq;
    b.centre = centre;
    b.radius = radius_m;
    b.turn = Quat{0, 0, 0, 1};
    b.stretch = 1.0f;
}

// 2026-12-17 (b264, Tefa: the collision markers need not be round): a tube with round ends drawn as ONE ball stretched
// from end to end (an egg shape the length of the tube plus a radius at each end, the tube's own thickness), turned so
// its y axis lies along a -> b
void tube(int index, const Vec3& a, const Vec3& b, float radius_m, Colour colour) {
    const Vec3 mid{(a.x + b.x) * 0.5f, (a.y + b.y) * 0.5f, (a.z + b.z) * 0.5f};
    ball(index, mid, radius_m, colour);
    if (index < 0 || index >= (int)g_ball.size() || !(radius_m > 0.0f)) return;
    const Vec3 d{b.x - a.x, b.y - a.y, b.z - a.z};
    const float len = std::sqrt(d.x * d.x + d.y * d.y + d.z * d.z);
    if (!(len > 1e-5f) || !std::isfinite(len)) return;   // a point: the ball as it is
    const Vec3 u{d.x / len, d.y / len, d.z / len};
    // the shortest turn taking (0, 1, 0) onto u
    Quat q{u.z, 0.0f, -u.x, 1.0f + u.y};
    if (q.w < 1e-5f) q = Quat{1.0f, 0.0f, 0.0f, 0.0f};    // u straight down: half a turn about x
    const float n = std::sqrt(q.x * q.x + q.y * q.y + q.z * q.z + q.w * q.w);
    BallObj& o = g_ball[index];
    o.turn = Quat{q.x / n, q.y / n, q.z / n, q.w / n};
    o.stretch = (len * 0.5f + radius_m) / radius_m;
}

void ball_rgb(int index, float r, float g, float b) {
    if (index < 0 || index >= (int)g_ball.size() || !std::isfinite(r) || !std::isfinite(g) || !std::isfinite(b)) return;
    float* c = g_ball[index].rgb;
    c[0] = std::fmin(1.0f, std::fmax(0.0f, r)); c[1] = std::fmin(1.0f, std::fmax(0.0f, g)); c[2] = std::fmin(1.0f, std::fmax(0.0f, b));
}

void want_mag_copy(int which) { (which == 1 ? g_floor_wanted_frame : g_copy_wanted_frame) = g_frame; }

bool mag_copy_ready(int which) {
    const Copy* c = copy_for(gun::now().object, which);
    return c != nullptr && c->stage == Stage::READY;
}

void mag_copy(const Vec3& position, const Quat& rotation, int rounds, int which, MO* gun_object) {
    Copy* c = copy_for(gun_object != nullptr ? gun_object : gun::now().object, which);
    if (c == nullptr || c->stage != Stage::READY || !std::isfinite(position.x) || !std::isfinite(rotation.w)) return;
    c->asked_frame = g_frame;
    c->position = position;
    c->rotation = rotation;
    c->rounds = rounds;
}

void pose() {
    using jointwriter::Owner;
    for (int i = 0; i < (int)g_ball.size(); ++i) {
        BallObj& b = g_ball[i];
        // 2026-12-17 (b261): "asked this frame or the frame before": fingerwall.cpp asks AFTER the flush (from the joints as
        // drawn), so its balls carry the last frame's number here; with "this frame only" they were shown and never
        // placed [measured b259 / b260: 44 made and shown, none seen near the hands]
        if (b.stage != Stage::READY || !b.shown || b.asked_frame + 1 < g_frame || !is_managed(b.transform)) continue;
        const float s = b.radius / SPHERE_HALF_M;
        // 2026-12-14 (RE8-136): a see-through twin is the same coloured ball turned INSIDE OUT (one axis mirrored): its near
        // half is then facing away and not drawn, so the hand and the gun inside show against its far half
        // (2026-12-18: only the twins' own slots; before, every slot from THRU_FIRST on was turned inside out, the
        // holster spots and the finger shapes with them)
        const bool inside_out = i >= THRU_FIRST && i < THRU_FIRST + THRU_COUNT;
        jointwriter::ask_transform(Owner::Pool, b.transform, b.centre, b.turn, Vec3{inside_out ? -s : s, s * b.stretch, s});
    }
    for (Copy& c : g_copy) {
        if (c.stage != Stage::READY || !c.shown || c.asked_frame != g_frame || !is_managed(c.transform)) continue;
        const Vec3 p = c.position;
        const Quat q = c.rotation;
        jointwriter::ask_transform(Owner::Pool, c.transform, p, q, c.scale);
        if (c.body != nullptr) jointwriter::ask_joint_world(Owner::Pool, c.body, Vec3{p.x, p.y - BODY_AWAY_M, p.z}, q);
        jointwriter::ask_joint_world(Owner::Pool, c.mag, p, q);
        if (c.mag2 != nullptr && c.have_rel2) jointwriter::ask_joint_world(Owner::Pool, c.mag2, p + rotate(q, c.rel2_p), qnorm(qmul(q, c.rel2_q)));
    }
    g_posed_seq = g_seq;
}

// 2026-12-20 (F-488 / RE8-212, Tefa in the headset on b279: the gun shapes "trail the gun when it moves"): the balls asked
// AFTER pose() this frame (gunshapes::place() and fingerwall's shapes ask after the joint writer's flush, from the gun and
// the hands as drawn) were placed only by the NEXT frame's pose(), so they showed where the gun was a picture ago. Here
// they are placed on the frame they were asked for. Our own objects only (pool.h): never a game joint, so rule 3 holds.
MO* object_transform(int index) { return index >= 0 && index < (int)g_ball.size() && g_ball[index].stage == Stage::READY ? g_ball[index].transform : nullptr; }

int pose_late() {
    int n = 0;
    for (int i = 0; i < (int)g_ball.size(); ++i) {
        BallObj& b = g_ball[i];
        if (b.stage != Stage::READY || !b.shown || b.asked_frame != g_frame || b.asked_seq <= g_posed_seq || !is_managed(b.transform)) continue;
        const float s = b.radius / SPHERE_HALF_M;
        const bool inside_out = i >= THRU_FIRST && i < THRU_FIRST + THRU_COUNT;
        if (jointwriter::place_own_object_now(b.transform, b.centre, b.turn, Vec3{inside_out ? -s : s, s * b.stretch, s})) ++n;
    }
    g_posed_seq = g_seq;
    return n;
}

} // namespace vr8::pool
