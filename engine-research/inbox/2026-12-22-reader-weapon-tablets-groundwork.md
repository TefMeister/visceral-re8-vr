# 2026-12-22 reader: groundwork for RE8-246, the weapon tablets

Written by the background reader of the 2026-12-22 live session. Read only: nothing was run or built, no source file was
changed, the board was only read. Rebuild 2 = `dev-archive/rebuild2/` (`native/src/`, `lua/`); old build (b178) =
`dev-archive/native/`; Andyalpa's originals = `dev-archive/original-lua/`.
Tags: `[inferred-static]` = read in code by me today; `[reported]` = a comment or note says it; `[hypothesis]` = my guess.

## 1. What is there today

### 1.1 quickcross.cpp (the part the tablets replace)

- It only re-arranges the GAME's own quick-slot cross while the game shows it. A hook on `app.GUIQuickEquip.onLateUpdate`
  remembers the cross and the time (`quickcross.cpp:26-29, 70-77`); at PrepareRendering the four slot panels
  `c_top / c_right / c_bottom / c_left` are moved onto the diagonals and the key texts renamed RIGHT SHOULDER / RIGHT HIP /
  LEFT HIP / LEFT SHOULDER (`:13-19, 79-100`) `[inferred-static]`.
- It reads no weapon, takes no weapon and opens nothing. It does nothing unless the game itself puts the cross up, which
  needs a D-pad press (board row RE8-246: "does nothing without a D-pad") `[reported]`.
- To take it out: `plugin.cpp:82` (include) and `:135` (install + pose), the two files, and
  `jointwriter::place_gui_now` (`jointwriter.cpp`, its last function), which exists only for it `[inferred-static]`.

### 1.2 How a quick slot's weapon is read (holsters.cpp)

- The slot is an OBJECT, not a number: `app.QuickSlotName`'s static field `Up` / `Right` / `Down` / `Left`, else
  `getValue(hash)` (`holsters.cpp:28-66`). A plain number threw every time `[reported, measured b254-b257]`.
- The item: `gunpick::active_inventory()` -> `getItemFromQuickSlot(slot object, false)` -> `gunpick::as_item_core()`
  (`holsters.cpp:80-93`; `gunpick.cpp` `as_item_core`). It is a weapon when its type derives from `app.WeaponCore`, a gun
  when from `app.WeaponGunCore` (`:95-103`).
- Its number: `item -> get_work -> get_itemID` (`item_id()`, `holsters.cpp:71-77`). The slot's item and the gun in
  hand's core are NOT the same object, so "is it the one in hand" is matched by number (`:68-70`, measured b259)
  `[reported]`. The knife has no gun core: a melee item in the slot with a non-gun in hand counts as the same (`:101-103`).
- Which spot is which slot: `holsters.h` TABLE: right shoulder = Up, right hip = Right, left hip = Down, left
  shoulder = Left.
- All of this (`slot_value`, `item_id`, `draw_from`) is file-local to holsters.cpp. The tablets need the same reads, so
  they must either live in holsters.cpp or these three get a line in holsters.h `[inferred-static]`.

### 1.3 How a weapon is taken (the request gate)

- `gate::ask(gate::Kind::GunPick, [s]() { draw_from(s); })` (`holsters.cpp:205`), made at the next
  `gate::run()` (UpdateBehavior pre, main thread, never without a player; `gate.h`).
- Inside it: `gunpick::equip_item(item, who)` = the player's weapon change part -> `set_RequestedItem(item)` then
  `equipWeapon(item, true)` (`gunpick.cpp:191-198`). Proven b252 `[reported]`.
- Putting away: `gunpick::put_away()` = `removeWeaponWithNoAction()` (`gunpick.cpp:204-210`), measured live with the
  LEMI, M1897 and knife (`holsters.h` step C) `[reported]`.
- A tablet pick is therefore one line: the same `gate::ask` with the picked spot's index. Nothing new is needed on the
  taking side `[inferred-static]`.

### 1.4 What B does now, and where a 0.25 s hold can be read

- **In the game's eyes:** right B is the pad's `RLeft` (the reload button), set every frame it is down
  (`lua/re8_vr.lua:443-445`) `[inferred-static]`.
- **In the plugin:** `lua/visceral_re8_bridge.lua:154-157` writes B's level to bridge slot `S_R_B = 47` each frame
  (`bridge.h:44`). One reader today: `reload.cpp:463-464` takes its press EDGE, and with a magazine seated that press
  takes the rounds out (the magazine release, `reload.cpp:523-525`) `[inferred-static]`.
- **Where to read the hold:** the same slot, in a frame step at UpdateBehavior pre (`plugin.cpp:108-109` is where
  gunpick and holsters run). Time the level with `now_s()`.
- **The clash to design around:** the magazine leaves on B's press edge, at once. Board row RE8-171 says "a short B
  press keeps its job ... held 0.25 s opens the wheel". As built, a hold would drop the magazine first. A short-press
  job that survives a hold has to fire on RELEASE before 0.25 s, not on the press `[inferred-static]`.
- **Keeping the game's own reload button quiet during a hold:** there is a ready pattern. The plugin writes slot 64
  (`S_BLOCK_FIRE`), the bridge script turns it into `_G.__visceral_block_fire` (`visceral_re8_bridge.lua:122-123`) and
  `re8_vr.lua:370` then does not hand the trigger over. A "block B" slot would work the same way at `re8_vr.lua:443`
  `[inferred-static]`. Whether it is needed: the game's own reload is already skipped for magazine guns
  (`reload.cpp:459`), but not for shotguns (note 2026-12-22e) `[reported]`.
- **The hand's place for highlighting:** bridge `S_RIGHT_AT` (room space, `holsters.cpp:186`), and
  `leftgrip::room_to_world()` (`holsters.cpp:223`) for placing things in the world.

## 2. The pool's rules, and a copy of a whole gun

### 2.1 The rules (pool.h:1-22)

- Everything the mod shows that the game does not have is made in pool.cpp only, on the main thread at UpdateBehavior
  pre, in steady play (player the same for `STEADY_S = 3 s`, hands the player's), one making step per `STEP_EVERY_S =
  0.1 s` (`pool.cpp:683-691`), and only for a thing a part has asked for.
- Made once, then only shown, hidden and moved. The pool never destroys one (a sphere that never became ready is the
  one exception, `throw_away`, `pool.cpp:415`). When the scene goes, the pool lets go and makes them again on ask.
- A part asks every frame; what nobody asked for is hidden through `set_DrawSelf` (`pool.cpp:665-681`). Places go
  through the joint writer: `ask_transform(Owner::Pool, ...)` at PrepareRendering (`pool.cpp:766, 772`), or
  `place_own_object_now` after the flush for things placed from the hands as drawn (`pose_late`, `:786`).
- Hard-won limits `[reported]`: a model's file must be asked for first and put on a part a couple of seconds later, or
  the part never becomes ready (`pool.cpp:24-31`); a material is set ONCE per object, a second `set_Material` crashed
  the game (`pool.h:26`); never measure a fresh mesh's box (`pool.h:27`).

### 2.2 How the second-magazine copy is made (step_copy, pool.cpp:587-638)

1. A free slot of `COPIES = 6`; `make_object` + `make_mesh` (a new `via.GameObject` in the scene's folder for made
   things, a `via.render.Mesh` part, one hold each).
2. Later steps: the gun in hand's own mesh part -> `getMesh` -> `setMesh` on the copy (the live resource, shared), tried
   again every 0.5 s for 10 s.
3. The gun's material onto it once (`get_Material` -> `set_Material`), the gun's plain draw settings copied
   (`copy_settings`, `:499-531`: without them the hand showed through it), `switch_on`.
4. Its joints found by name on the copy's own transform (`Body`, `Magazine`); a copy made this way HAS the mesh's joints
   and they take writes `[reported, measured 2026-11-11, both shotguns]`.
5. Shown as a magazine only by switching mesh parts (`set_look`, `:540-580`) and putting `Body` 100 m away (`:773`).

So a whole-gun copy is the same recipe with steps 4-5 left out: every part on, no joint moved. The code is nearly
there `[inferred-static]`.

### 2.3 What a copy of a gun that is NOT in the hand needs

- **Everything in step_copy is keyed to `gun::now()`**, the gun in hand: its object, its mesh, its transform's scale
  (`:588-621`), and `set_look` refuses any other gun (`:545`). A tablet copy needs the mesh of an item that is not in
  hand. That is the one real gap.
- **Reaching a holstered weapon's object:** in Village a gun is an item, not a component; "its object is its owner"
  (`Agent.get_owner`; `modding-notes/2026-10-18-manual-reloads-from-re7.md:98-99`) `[reported]`. Rebuild 2 reads the gun
  in hand the same way (`gun.cpp:81-82`, field `<owner>k__BackingField`). The object's name is `ri####_Inventory`
  (`gun.h:21`; the survey's "new gun object ri3042_Inventory").
- **Has it been done for holstered weapons? Yes, in Andyalpa's holster visuals**
  (`dev-archive/original-lua/autorun/re8_vr_holster_visuals.lua`, also shipped in b178's `native/lua/`): slot item ->
  `get_GameObject` / `get_owner` (`:120-131`) -> its `via.render.Mesh` (`:501-520`) -> `getMesh` + `get_Material`
  (`:577-600`) -> a new object + mesh part, `setMesh(shared resource)`, `set_Material(shared)` (`:905-1000`). "This is how
  Andyalpa's holster visuals draw (and they draw)" (`modding-notes/2026-10-25b-pd-the-bolt-stole-the-hand.md:151`)
  `[reported]`. So an item in a slot does have an object with a mesh part that can be read while it is not in hand.
- **But not proven for every case** `[reported]` + `[hypothesis]`: the same file says "Inventory medicine mesh holders
  are often empty until equipped" and then makes the resource from its file path instead (`:942-962`,
  `sdk.create_resource`). Whether a GUN's holder can be empty before its first draw in a scene is not written down
  anywhere I found. The fallback (the mesh's path read once from the gun when it IS in hand, or a per-gun path table) is
  the safe second route; the pool already makes resources from paths for the spheres (`pool.cpp:253-266`).
- **How the game's own item case draws models:** nothing found in notes or recon. The Duke's shop wall is a 3D mesh
  ("ShopBg", `visceral_re8_emporium_shop.lua:9-11`) `[reported]`; how the case or the Gunsmithy shows a gun is not
  recorded.
- **Counts and room:** `COPIES = 6` is shared with the hand's and the floor's magazine copies (two per magazine gun met).
  Four tablet guns need their own slots, or a bigger number. Each copy is 2-3 making steps at 0.1 s; four guns plus
  four tablets are ready about a second or two after the first ask, so ask from the start of play (as
  `pool::want_mag_copy()` does), not at the B press `[inferred-static]`.
- **Size and turn:** the copy takes the gun transform's scale (`:621`). A whole gun on a tablet needs its own size (a
  rifle and a pistol on equal tablets) and a display turn; the mesh's box must not be measured on a fresh part
  (`pool.h:27`), so sizes per gun come from a table or from the gun shapes already kept in `gunshapes.json`
  `[hypothesis]`.
- **Draw order:** the copies take the gun's draw settings, which include "over everything" (IgnoreDepth; the gun and
  hands are drawn that way, `pool.cpp:73-76`). A gun floating in front of a tablet must draw in front of the tablet;
  two "over everything" objects sort by something not written down. Needs one look in the game `[hypothesis]`.
- **A slot whose weapon changes** (the player re-assigns a slot): a copy is tied to one gun object (`Copy::gun_object`)
  and is never destroyed, so a changed slot needs a new copy and leaves the old one hidden until the scene goes.

## 3. A flat panel for the tablet, and the Emporium look

- **The pool has no flat panel, quad or textured object.** It has two sphere models (`SPHERE_MESHES`, `pool.cpp:38-39`)
  and the gun-mesh copies, nothing else `[inferred-static]`.
- **What could serve as a tablet with what is there:**
  - A stretched test ball: a pool sphere takes a separate size per axis (`ask_transform` with a Vec3 scale; `tube()`
    already stretches one, `pool.cpp:713-728`). Scaled thin it is a rounded slab, not a rectangle, in one flat colour.
  - Its colour: the ball's material takes a tint through `BaseColor` and a texture through the slot `BaseMetalMap`
    (`pool.cpp:49-55, 313-339`; `setMaterialTexture` is already called with `NullWhite.tex`). So a parchment or
    Emporium picture could in principle go on that slot, but it would be wrapped round a ball's UVs `[hypothesis]`.
  - A real rectangle needs a box or plane model from the game's files; none is named in notes or recon. Finding one is
    its own small job (and each new model needs the file-first, ready-check steps of `step_ball`).
- **The other route, the game's own GUI:** quickcross shows GUI panels can be moved from the plugin
  (`place_gui_now`), and the old Emporium menu drove the game's real shop screens (`app.GUIManager.createGUI(hash)`,
  `set_Message`; `visceral_re8_emporium_shop.lua:7-17`, `modding-notes/2026-11-04-the-dukes-shop-by-name.md`)
  `[reported]`. But a GUI panel is flat on the screen layer: a 3D gun "floating in front" of it is a depth question
  nobody has looked at, and `set_FontSize` on GUI text crashed the game (`quickcross.h:11-12`) `[reported]`.
- **The Emporium look, as written down:**
  - "a dark red wall with three framed parchment cards ... each with a curly title and a one-line motto"
    (`dev-archive/native/lua/visceral_re8_emporium.lua:7-9`) `[reported]`.
  - Colours picked for the imgui version (`:54-69`, 0xAABBGGRR): wall `0xF00E104A` (dark red), lettering `0xFFAAD6E8`
    (cream gold), card `0xFF98B6C6` (parchment in shade), lit card `0xFFCCE6F0`, ink `0xFF142030`, frames `0xFF488CB0`
    (gold), marks `0xFF141878` (dark red). Fonts: Georgia italic for titles (`:48-52`). These were chosen by eye, not read
    from the game's textures `[inferred-static]`.
  - No texture file of the shop (card frame, parchment) is named anywhere in notes or recon. The real cards live in the
    GUI "ShopMenu" (`si_list0..2`, texts `m_name0` / `m_name1`; `emporium_shop.lua:12-13`).

## 4. The board rows (read only, `~/claude-memory/status/visceral-re8-vr.md`)

- **RE8-246** (line 57), in full: "DESIGN FROM TEFA 2026-12-22 14:0x: "weapon 3d object floating in front of a emporium
  rectangle tablet, vertical sides longer, choose by holding B and moving the motion controller to select, let go to
  pick". So: four upright (portrait) tablets in the Duke's Emporium look, each with its weapon as a 3D model floating in
  front of it; B HELD shows them, the hand's movement picks one (highlighted), letting B go takes it. Open: where the
  four stand (a row or a cross in front of the hand), which four weapons (the quick slots), what an empty slot shows.
  Not built. Earlier: B HELD OPENS THE WEAPON TABLETS (Tefa 2026-12-22: "10 no, B held opens the weapon tablets, 4 of
  them on the screen in the design of Dukes Emporium - still have to build this"): four tablets on the screen in the
  Duke's Emporium look, one per weapon spot, picked from there; it takes the place of the D-pad cross. The cross part
  built in b290 (quickcross.cpp) is not what he wants and does nothing without a D-pad: take it out when this is built.
  Goes with RE8-234 (the Emporium menu port). B held 0.25 s is the weapon-wheel hold of every game (memory
  universal-controls). Design with Tefa first." `MODEL: OPUS`
- **RE8-234** (line 70): "PORT (Tefa 2026-12-22: all of b178 into rebuild 2, 'keep all'): The VR options menu dressed as
  the Duke's Emporium. Rebuilt to rebuild 2's rules, not copied. Where: old: emporium*.lua, menu lua." `MODEL: OPUS`
- **RE8-220: there is no row with that ID.** It appears only in the order line (line 52: "then RE8-220 ... RE8-236 in
  number order") and inside RE8-246's text (the cross built in b290). In the source it is the quick-slot cross
  (`quickcross.h`) and the holster's put-back step C (`holsters.h`).
- Two related rows: **RE8-171** (line 106): "WEAPON WHEEL ON A B LONG PRESS, 0.25 s ... a short B press keeps its job
  (reload where B reloads); held 0.25 s opens the wheel". And an un-numbered row (line 174): "THE CROSS ON THE THUMB REST
  ALONE, ONLY THE CHOSEN SLOT ... `app.GUIQuickEquip.openQuickEquip` and `set_closeTimer` are the door".

## 5. What the design note must answer

1. **Tablet = a world object or the game's GUI?** A pool object (needs a flat model found first, or accepts a
   stretched ball) or GUI panels (flat, real Emporium art within reach, but the 3D gun in front is unproven).
2. **B's short press.** It drops the magazine on the press edge today. Move that to "released before 0.25 s", or
   accept the magazine leaving when the tablets open?
3. **Is the game's own reload button (B = RLeft) held back while the tablets are up**, and for which guns?
4. **Where the four stand and what they hang from:** the head (like the holster spots, `holsters::body_spot`), the hand
   at the moment of the hold, or the room. A row or a cross; how far; how big.
5. **How the hand picks:** the hand's offset from where it was when the hold began (direction only, like a wheel), or
   the hand's real place against each tablet's place. A dead zone in the middle = let go with nothing picked?
6. **What the highlight is** (bigger, lit colour, the gun turning) with a material that can be set only once per object.
7. **Which four:** the quick slots as they are (right shoulder / right hip / left hip / left shoulder), in that
   layout or not; what an empty slot, a slot with medicine, and the weapon already in hand show; does picking the one
   in hand put it away (the holster's step C rule)?
8. **Where each gun's mesh comes from when it is not in hand:** the slot item's own object (Andyalpa's route), with a
   path fallback; and what happens before a gun's holder is filled.
9. **Each gun's size and turn on its tablet**, without measuring a fresh mesh.
10. **Draw order:** gun in front of tablet, both against the hands and the world (in the world, or over everything).
11. **How many pool slots** for whole-gun copies, and what happens when a slot's weapon changes.
12. **When they are made:** asked from the start of play so they are ready at the first hold; what the first hold
    shows if they are not.
13. **When the tablets may not open:** mid-reload, a magazine in the hand, a rack due, a cutscene, the app's puppet on.
14. **Sounds and rumble** on open, on highlight change, on pick.
15. **What comes out with quickcross.cpp** (the hook, `place_gui_now`, the "quickcross" switch) and whether the
    un-numbered "cross on the thumb rest" row is closed by this.
16. **How it shares with RE8-234** (the Emporium menu port): one look, one set of colours or art, built once.
