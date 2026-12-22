// poolmake.cpp -- see poolmake.h. Moved out of pool.cpp on 2026-12-22, unchanged.
#include "poolmake.h"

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

namespace vr8::poolmake {

namespace {
constexpr uint32_t RENDER_OUTPUT_ALL = 31u;  // via.render.RenderOutputID.All when the game does not tell
const wchar_t* const FOLDERS[] = {L"ModdedTemporaryObjects", L"Debug", L"Master"};
} // namespace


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

} // namespace vr8::poolmake
