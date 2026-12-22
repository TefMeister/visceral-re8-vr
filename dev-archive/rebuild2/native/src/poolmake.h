// poolmake.h -- rebuild 2 (2026-12-22): HOW THE POOL MAKES AN OBJECT, in one place for pool.cpp and poolshow.cpp.
//
// Moved out of pool.cpp unchanged (pool.cpp stood at 800 lines; the weapon tablets, RE8-246, need the same steps).
// Rule 4 still holds: only the pool's files (pool.cpp, poolshow.cpp) call these, on the main thread, in their making
// steps. What each rests on is written in pool.h and beside each function in poolmake.cpp.
#pragma once
#include "base.h"

#include <vector>

namespace vr8::poolmake {

inline void* as_arg(bool b) { return (void*)(uintptr_t)(b ? 1 : 0); }
// a method called straight (a static one, or one met by listing a type's methods): the arguments as a named list
inline auto invoke(API::Method* m, MO* self, std::vector<void*> args) { return m->invoke(self, args); }

bool valid(MO* go);                                  // the game says the object still exists
MO* current_scene();
MO* make_object(const wchar_t* name);                // a new, empty object in the scene's folder for made things; ONE add_ref
MO* make_mesh(MO* go);                               // its via.render.Mesh part; ONE add_ref
MO* holder_of(API::Resource* res, const char* holder_type);   // a resource in a holder for the game's setters; ONE add_ref
uint32_t render_output_all();
void switch_on(MO* go, MO* mesh);                    // enabled, drawn by default, every render output; hidden until asked
void let_go(MO*& go, MO*& mesh);                     // rule 7: our two holds back, nothing else touched
void copy_settings(MO* from, MO* to);                // a mesh part's plain drawing settings onto another, once

} // namespace vr8::poolmake
