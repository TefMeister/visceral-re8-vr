// xrmini.h -- rebuild 2 (2026-12-31, RE8-210): the few OpenXR 1.0 shapes pullread.cpp needs, written out so that no header has to be
// carried along. The numbers and the layouts are the published standard's (they never change within version 1); pulltest.cpp checks
// them against the real openxr.h when that file is on this PC.
#pragma once
#include <cstdint>

namespace vr8::xr {

using Result = int32_t;            // 0 = success, below 0 = an error
using Handle = uint64_t;           // XrInstance, XrSession, XrActionSet, XrAction (pointers on 64 bit, never looked into)
using Path = uint64_t;
enum : int32_t { TYPE_STATE_BOOL = 23, TYPE_STATE_FLOAT = 24, TYPE_ACTION_CREATE = 29, TYPE_SUGGESTED = 51, TYPE_STATE_GET = 58 };
enum : int32_t { INPUT_BOOL = 1, INPUT_FLOAT = 2 };

struct ActionCreateInfo { int32_t type; const void* next; char name[64]; int32_t kind; uint32_t hands; const Path* hand_paths; char shown_name[128]; };
struct Binding { Handle action; Path path; };
struct SuggestedBindings { int32_t type; const void* next; Path profile; uint32_t count; const Binding* bindings; };
struct StateGetInfo { int32_t type; const void* next; Handle action; Path hand; };
struct StateBool { int32_t type; void* next; uint32_t now; uint32_t changed; int64_t changed_at; uint32_t active; };
struct StateFloat { int32_t type; void* next; float now; uint32_t changed; int64_t changed_at; uint32_t active; };

using CreateActionFn = Result(__stdcall*)(Handle set, const ActionCreateInfo*, Handle* action);
using SuggestFn = Result(__stdcall*)(Handle instance, const SuggestedBindings*);
using StateBoolFn = Result(__stdcall*)(Handle session, const StateGetInfo*, StateBool*);
using StateFloatFn = Result(__stdcall*)(Handle session, const StateGetInfo*, StateFloat*);
using StringToPathFn = Result(__stdcall*)(Handle instance, const char*, Path*);

} // namespace vr8::xr
