# RE8-160 step B: why getItemFromQuickSlot failed, and the call that should work (static reader, 2026-12-17)

Source: the type database read off re8.exe on disk with `flat-to-vr-RE-toolkit/tools/tdb-read.py` (no game touched),
Andyalpa's `dev-archive/original-lua/autorun/re8_vr_holster.lua`, our `rebuild2/native/src/holsters.cpp` + `gunpick.cpp`.
Nothing here was run in the game: every claim is static unless tagged [measured] (= b254-b257's own log, from the notes).

## 1. The real signature

- `app.Inventory.getItemFromQuickSlot(app.QuickSlotName.Value slot, System.Boolean isSafety)` returns `app.ItemCore`.
  Instance method (not static), on `app.Inventory`, which is what `InventoryManager.get_activeInventory()` returns, so the
  object we call it on is right. Only one overload. [inferred-static]
- **The first argument is a managed OBJECT, not a number.** `app.QuickSlotName.Value` has parent `System.Object` (the same
  tool prints `System.ValueType` for a real struct such as `via.vec3`), so it is a reference type: a small class with
  `V : Int32` and `H : UInt32`, `get_value()`, `get_hash()`. [inferred-static]
- That explains b254-b257 [measured + inferred]: passing `(void*)n` hands the game the "object" at address 0..7, the
  call throws, REFramework reports `exception_thrown`, `gunpick::call` returns false = "failed" (not "empty").
- `app.QuickSlotName` is a plain class (no instances) holding the four slots as **static fields of type Value**:
  `Up` +0x10, `Down` +0x18, `Right` +0x20, `Left` +0x28 (8 apart = pointers), plus constants
  `UpHash = 2032792067`, `DownHash = 2311674127`, `RightHash = 249966296`, `LeftHash = 4093525667`, `CountOf = 4`, and
  static `getValue(UInt32 hash) -> Value`. [inferred-static]
- So b255/b256's "addresses 32 bytes apart" were the four Value objects' addresses (low 32 bits): each object is a
  16-byte header + V + H = 0x18, rounded to 0x20. holsters.cpp's "one pointer in" read hit the object header, not V (V
  sits at object+0x10). [measured numbers; reading inferred-static]
- `app.InventoryManager.QuickEquipSlotNo` does not exist in RE8's type database (`find` gives nothing). [inferred-static]
- The V numbers (Up = 0? ...) are set in `.cctor` and are NOT readable statically; not needed, the object is passed. [hypothesis that they run 0..3 in field order]

## 2. Andyalpa's route (what actually works in his script)

- Inventory: `app.Inventory` component on the player GameObject (`find_player_component("app.Inventory")`), else
  `InventoryManager:get_activeInventory()`. [inferred-static, from his code]
- Slot: `sdk.find_type_definition("app.QuickSlotName"):get_field("Up"):get_data(nil)` (his `statics.generate` of
  `app.InventoryManager.QuickEquipSlotNo` always falls through, the type is absent). In Lua `get_data(nil)` on a static
  reference-type field returns **the Value object itself**. [inferred-static]
- Call: `inventory:call("getItemFromQuickSlot", ValueObject, false)` (then `true` as a retry). Result: `app.ItemCore`;
  `resolve_item_internal` keeps it (already an ItemCore). [inferred-static]
- His other fallbacks are dead in RE8: `get_ItemSlotManager`, `getQuickSlotItem`, `itemSlotNo2QuickSlotNo`,
  `getSelectItemSlotNo`, `setQuickSlot` are not in the type database at all. [inferred-static]
- Equip: `apply_dpad_weapon_equip(item_internal, ...)` (the weapon-change request), the same family as our gunpick.

## 3. What gunpick needs

`gunpick::equip_item(MO* item, who)` already takes an item core: `PlayerWeaponChange.set_RequestedItem(app.ItemCore)` then
`equipWeapon(app.WeaponCore, Boolean)` [verified-live b252, n=3]. `getItemFromQuickSlot` returns `app.ItemCore`; a gun is
`app.WeaponGunCore -> WeaponShootableCore -> ... -> app.WeaponCore -> app.ItemCore`, so the returned object can go straight
in. holsters.cpp's existing tail (as_item_core, WeaponGunCore check, already-in-hand check, equip_item) stays as is.

## 4. Proposed C++ (replaces slot_number and the int argument)

```cpp
// the game's quick slot object (app.QuickSlotName.Value) by name, "Up" / "Down" / "Right" / "Left"
MO* slot_value(const char* name) {
    auto* td = API::get()->tdb()->find_type("app.QuickSlotName");
    if (td == nullptr) return nullptr;
    if (auto* f = td->find_field(name); f != nullptr && f->is_static()) {      // route 1: the static field holds the object
        void* data = f->get_data_raw(nullptr);
        MO* v = data != nullptr ? *(MO**)data : nullptr;
        if (is_managed(v)) return v;
    }
    struct H { const char* n; uint32_t h; };                                    // route 2: QuickSlotName.getValue(hash)
    static constexpr H HASH[] = {{"Up", 2032792067u}, {"Down", 2311674127u}, {"Right", 249966296u}, {"Left", 4093525667u}};
    for (const auto& e : HASH) {
        if (std::strcmp(e.n, name) != 0) continue;
        if (auto* m = td->find_method("getValue"); m != nullptr) {              // static: invoke with a null object
            auto r = m->invoke(nullptr, {(void*)(uintptr_t)e.h});
            if (!r.exception_thrown && is_managed((MO*)r.ptr)) return (MO*)r.ptr;
        }
    }
    return nullptr;
}

// in draw_from(s):
MO* v = slot_value(sp.slot);
int32_t vnum = -1; gunpick::call(v, "get_value", {}, nullptr, &vnum, sizeof vnum);   // logged once: learns Up/Down/... numbers
MO* got = nullptr;
if (v == nullptr || !gunpick::call(inv, "getItemFromQuickSlot(app.QuickSlotName.Value, System.Boolean)",
                                   {(void*)v, (void*)(uintptr_t)0}, &got) || !is_managed(got)) { /* log: empty or failed */ }
// then unchanged: as_item_core(got) -> is_derived_from("app.WeaponGunCore") -> != gun::now().core -> gunpick::equip_item
```

Notes:
- `gunpick::call` cannot do the static `getValue` (it refuses a non-managed `o`), hence the direct `invoke(nullptr, ...)`.
- Keep the call on the request gate (main thread), as now. The static objects are owned by the class; no add_ref needed
  for a same-frame use. [inferred]
- `isSafety = false` as Andyalpa; its exact meaning is unknown. [hypothesis: true skips items unsafe to equip now]
- A third route with no Value object at all, if both above fail: `app.Inventory.getQuickSlotFromItem(app.ItemCore) -> UInt32`
  for each owned gun (gunpick's KNOWN list via findItems), compared with the four hash constants. [hypothesis that it
  returns the slot hash; `InstanceWork.QuickSlotHash` / `equipToQuickSlot(UInt32 hash, ...)` point that way]
- Remove the `(void*)(intptr_t)n` probe loop over 0..7: it can only throw.

## What is measured vs inferred

Measured: only b254-b257's log (the call failing for 0..7, the four static reads 32 bytes apart). Everything else is read
off the exe's type database or the Lua source, not run. The proposal is untested; the first live run proves or disproves it.
