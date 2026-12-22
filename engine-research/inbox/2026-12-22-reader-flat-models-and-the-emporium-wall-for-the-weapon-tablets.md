# 2026-12-22 reader: a flat box for the weapon tablets (RE8-246 T2), and the Duke's Emporium wall is a world model

Written by the background reader of the 2026-12-22 live session. Read only: the game was not launched or attached to, no
source file was changed, nothing was written to the game folder, nothing built.
Tags: `[measured]` = read by me today out of the file itself (bytes of the installed game's archives, or a log line);
`[inferred-static]` = seen as a name in a list or read in code; `[reported]` = one of our notes says it (cited);
`[hypothesis]` = my guess. **Nothing here was drawn in the game.** Every "it should draw" below is a hypothesis until T2.

## 0. Short answers

1. **A list of the game's file paths exists on this PC** `[measured]`:
   `D:\RE2 REFramework builds\tools\REE.PAK.Tool\Projects\RE8_STM_Release.list` (113,918 paths, Ekey's community list
   that ships with REE.PAK.Tool; 6,707 models, 6,106 material files). The repo itself holds none.
2. **The plain box exists:** `re_engine_library/vfx_library/mesh/mesh_primitive/cube.mesh`, a 1 m cube, 12 triangles,
   one material named `lambert1` `[measured]`. It has no material file of its own, but
   `environment/stage/resource/st10/st10_074_center_etc/st10_074_center_etc.mdf2` is a one-material file whose material
   is also named `lambert1`, on the SAME shader as the test ball's (`Env_Default_Dirt`), with the same variables the
   pool's `paint()` writes (`BaseColor`, `BaseMetalMap`, `Metallic`, `Roughness`) and blank textures `[measured]`. So
   cube + that file should be a box the pool can colour with the code it has `[hypothesis]`.
3. **The Duke's Emporium wall is a world model, by name** `[measured]`: the game's prefab `gui/prefab/guishopbg.pfb`
   (the "ShopBg" of note 2026-11-04) names exactly two resources:
   `Environment/Props/Resource/sm8X/sm84_176_Menu/sm84_176_Menu_00.mesh` and `...sm84_176_Menu_00.mdf2`. It is a flat
   123.4 x 67.8 x 2.5 cm panel: the cloth wall, one card, and ornaments in the two lower corners. That is the real
   "ornamented Emporium backdrop", loadable the way the pool loads the test ball `[hypothesis until drawn]`.

## 1. How this was read (so it can be done again)

- The list gives names only. To know more than a name I pulled the candidate files out of the installed game's archives
  into a scratch folder OUTSIDE the game folder and the repo, with the tool we already have:
  `~/github-backups/re-village-scope-vr/dev-archive/tools/ree_pak_extract.py "<game folder>" <scratch> <path> ...`
  (reads `re_chunk_000.pak` and its patches, later patches win; it only reads). Nothing pulled is in git and nothing
  must be: they are the game's files.
- A pulled file = **the installed game has it** `[measured]`. Every path in section 2 and 3 was pulled. Paths that begin
  with `_ge/` (the Winters' Expansion) were NOT in the base archives (933 of the list's 6,106 material files were
  missing, 889 of them `_ge/` ones; the other 44 are stray names the installed game does not have): do not use `_ge/`
  paths, and a name from the list is not proof the file is installed until it has been pulled.
- From each model file I read: its box, its material names in order, its triangle count, whether it has a skeleton;
  from each material file: its material names, shader and textures. The reading was checked against a known number:
  the test ball came out 6.0 cm wide, the pool's own `SPHERE_HALF_M = 0.030` `[measured, both]`.
  Model header as read (version 2101050001, RE-Mesh-Editor's `file_re_mesh.py` is the source of the layout): 13 offsets
  from byte 24; the main block at the first one holds counts (8 bytes), a sphere (16), the box min and max (16 + 16);
  material names through the name table and the material remap table.
- The shapes were looked at: a flat-shaded front and side view of each, one colour per material (two sheets, kept in
  the session's scratch folder, not in git; the main session has the path in my report).

**The path form the pool uses** (`SPHERE_MESHES`, `SPHERE_MATERIAL`, `WHITE_TEXTURE` in `pool.cpp`): the list's path
without the leading `natives/stm/` and without the trailing version number (`.2101050001`, `.19`, `.30`). Case does not
matter to the archive (it is looked up by a lower-case and an upper-case hash). Resource types as `sphere_files_ready()`
makes them: `via.render.MeshResource`, `via.render.MeshMaterialResource`, `via.render.TextureResource`.

## 2. The rule that decides which material file fits which model

- `[reported, verified-live 2026-11-25, flat, n=1]` (note 2026-11-25b:140-141): "a mesh must name the same materials,
  in the same order, as its mdf2, or the engine takes none".
- `[measured]` material names: the test ball's model and its own file both say `sm00_111_TestBall_A_Mat`. The plain
  sphere `vfx/mesh/mesh_primitive/sphere_mediumpolygon.mesh` says `lambert1`. So the test ball's material file on the
  plain sphere is a name mismatch, which fits the pool's own finding "the same .mdf2 on the plain sphere model draws
  nothing" (`pool.cpp`, the SPHERE_MATERIAL comment) `[hypothesis: that this is the reason]`.
- `systems/effect/vfx_default_axis.mdf2` is also `lambert1` (shader `VFX_Default_Simple`, emissive only) `[measured]`;
  the pool's note says it took on the sphere (`get_MaterialNum 1`) and drew nothing. So a matching name is needed but
  is not enough: the shader matters. `Env_Default_Dirt` is the one shader proven to draw from the pool (the test ball).
- One-material `lambert1` files on `Env_Default_Dirt` `[measured]`: `environment/stage/resource/st10/` +
  `st10_074_center_etc/st10_074_center_etc.mdf2`, `st10_068_cemetery_etc/st10_068_cemetery_etc.mdf2`,
  `st10_048_fjord_out/st10_048_fjord_out.mdf2`, `st10_040_court_out/st10_040_court_out.mdf2`,
  `st10_046_domitcastle_out/st10_046_domitcastle_out.mdf2` (all with blank textures: `NullBaseMetallic`,
  `NullNormalRoughness`, `NullATOD`, `NullBlack`), and `environment/props/resource/sm2x/sm24_017_dirtyclothrack/`
  `sm24_017_dirtyclothrack_00.mdf2` (dirty plastic textures). Those six are all there are on that shader; the other 78
  `lambert1` files (84 in all) are effect, water and GUI shaders.

## 3. The candidates, ranked

All `[measured]` for: present in the installed game, size, materials, triangles. All `[hypothesis]` for: draws when put
on a pool object. Sizes are the model's own box in cm (x left-right, y up, z front-back in the model's frame).

### For one tablet (a flat portrait box, 12 x 19 cm asked)

| # | model (pool form) | material file (pool form) | what it is | why / catch |
| --- | --- | --- | --- | --- |
| 1 | `re_engine_library/vfx_library/mesh/mesh_primitive/cube.mesh` | `environment/stage/resource/st10/st10_074_center_etc/st10_074_center_etc.mdf2` | a plain cube, 100 x 100 x 100, centred, 24 points, 12 triangles, 1 UV set, material `lambert1` | scale 0.12, 0.19, 0.01 = the tablet (the pool already scales per axis: `tube()`). Same shader and variable names as the test ball, so `paint()` (colour, white map, matte) should work unchanged. Catch: the pairing is by name only, never drawn. If it shows the see-through checker look, the material did not take |
| 2 | `environment/props/resource/sm5x/sm55_012_book/sm55_012_book_00.mesh` | `environment/props/resource/sm5x/sm55_012_book/sm55_012_book_00.mdf2` | a closed book, a plain block 25.5 x 4.8 x 17.4, 110 triangles (3 detail levels), material `sm55_012_Book_A_Mat__Env_Default`, shader `Env_Default_Dirt` | a model WITH its own file, the exact kind of pair the test ball is (prop + own mdf2, same shader), so the safest to draw. Lies flat (thin axis y). Book-cover picture unless painted white as the ball is |
| 3 | `environment/props/resource/sm5x/sm50_006_clipboard/sm50_006_clipboard_00.mesh` | `.../sm50_006_clipboard/sm50_006_clipboard_00.mdf2` | a clipboard, 26.1 x 1.7 x 35.5 (ratio 0.74), 484 triangles, one material, `Env_Default_Dirt` | already portrait and thin; rounded corners; a small metal clip on one short edge. Origin at its underside (y 0 to 1.7) |
| 4 | `vfx/mesh/mesh_primitive/plane.mesh` | the same `st10_074_center_etc.mdf2` | a flat square, 100 x 100 x 0, 2 triangles, material `lambert1` | thinnest possible; probably seen from one side only (2 triangles) |
| 5 | `environment/props/resource/sm9x/sm91_166_villagememo/sm91_166_villagememo_00.mesh` | `.../sm91_166_villagememo/sm91_166_villagememo_00.mdf2` | a sheet of old paper, 46.7 x 0.6 x 60.6 (ratio 0.77), 28 triangles, one material, shader `Env_Default_v2` | real parchment with writing on it, for a "parchment card" look. Different shader: `paint()`'s variable names (`BaseMetalMap`) are not in it (its colour map is `BaseDielectricMap`) |

Looked at and dropped: `sm51_058_choppingboard_00` (25 x 2 x 38, but a handle hole and cut corners);
`sm90_095_tombstoneplate_00` (a broken slab); `sm83_289..294` and `sm35_201..206` "ornamental plates" (round dishes,
not panels); `sm81_143_doorplate_00` (a relief of a bottle and grapes); `sm84_138_recipememo_00` (a rolled scroll);
`sm91_104 / 100 / 132` memos (crumpled sheets); `sm54_013_frame_00`, `sm54_005 / 006_pictureframe_00` (oval frames).

### For the ONE ornamented Emporium backdrop

| # | model (pool form) | material file | what it is | why / catch |
| --- | --- | --- | --- | --- |
| 6 | `environment/props/resource/sm8x/sm84_176_menu/sm84_176_menu_00.mesh` | `environment/props/resource/sm8x/sm84_176_menu/sm84_176_menu_00.mdf2` | **the Duke's shop wall itself** (named in `gui/prefab/guishopbg.pfb`). 123.4 x 67.8 x 2.5, 1,408 triangles, no skeleton, 3 materials in this order: `sm84_176_Menu_A_Mat__Env_2Layer_Common_Dirt` (the cloth wall, 42 triangles, the whole rectangle), `sm84_176_Menu_C_Mat__Env_1Layer_Common_Dirt_DecalBlend` (ONE flat card, 2 triangles, 42.5 x 52.5 cm, on the right half: x +10 to +52.5, y -24.6 to +27.9, 3 mm in front), `sm84_176_Menu_B_Mat__Env_Default_AlphaTest_v2` (ornaments in the two lower corners only, 1,364 triangles, up to 1.6 cm proud) | the real thing, and it is known to show in VR when the game puts it up (note 2026-11-04: ShopBg "is a mesh, VR-visible"). Front is +z. Catches: landscape, not square (see below); the card sits off-centre; three materials (the pool sets a material file once per object, which covers all three); in the shop the game lights it with its own lamps (`gui/prefab/shoplight/spotlight_00..02.user`), in a dark room it may be dim |
| 7 | `environment/props/resource/sm5x/sm54_025_goldpictureframe/sm54_025_goldpictureframe_00.mesh` | `.../sm54_025_goldpictureframe/sm54_025_goldpictureframe_00.mdf2` | a gilded picture frame, nearly square: 109.6 x 115.7 x 9.3, 1,362 triangles, 2 materials (the frame; a painting 70 x 88.5 inside it) | square with ornaments as it stands. Origin at its foot (y 2.8 to 118.5). The painting inside is some wall picture (not looked at); the tablets would stand in front of it. NOT `_01` of the same folder: that one is a whole room corner (15 parts, 3.8 m) |
| 8 | `environment/props/resource/sm5x/sm54_012_frame/sm54_012_frame_00.mesh` | `.../sm54_012_frame/sm54_012_frame_00.mdf2` | a heavy carved rectangular frame with a canvas, 191.7 x 151.6 x 16.6, 2,600 triangles, 2 materials | the most ornate rectangle; landscape 1.26 : 1 |
| 9 | `environment/props/resource/sm9x/sm93_000_mapdomi/sm93_000_mapdomi_00.mesh` | `.../sm93_000_mapdomi/sm93_000_mapdomi_00.mdf2` | a framed board with a paper map (the castle's), 114.3 x 79.1 x 4.5, only 82 triangles, 2 materials | cheap and plain-framed; the map's picture is on it |
| 10 | `environment/props/resource/sm5x/sm54_007_pictureframe/sm54_007_pictureframe_00.mesh` | `.../sm54_007_pictureframe/sm54_007_pictureframe_00.mdf2` | a plain moulded rectangular frame with a picture, 51.7 x 37.0 x 5.0, 392 triangles, 3 materials | simple frame, already near the size wanted |

**Tefa's "just a square, with ornaments" against the wall's real shape (123 x 68):** three ways, for the first picture
from the game: (a) the wall at one scale, landscape, the four tablets in front of it (a 2 x 2 block of 12 x 19 tablets
with 3 cm gaps is 27 x 41, so the wall at scale 0.65 is 80 x 44: wide margins left and right); (b) the wall squashed to
a square by a per-axis scale (x 0.40, y 0.73 for 50 x 50): the corner ornaments get narrow; (c) number 7, the gilded
frame, which is square already. The card on the wall (the yellow part in my sheet) will sit behind the right-hand
tablets unless it is switched off: `pool.cpp`'s `set_look()` already switches a copy's parts with `setPartsEnable`;
whether the card is its own "part" in that sense, or whether a per-material switch exists (the REFramework connector
has a tool named `reframework_set_material_visibility`), is not known `[hypothesis]`: one look with the connector.

## 4. The shop's flat art (for RE8-234 and the cards' look)

- `[measured]` (the prefabs' own strings): `guishop.pfb` -> `GUI/ui0000/uiShopBody.gui`; `guishopmenu.pfb` (the three
  cards) -> `GUI/ui2600/gui/ui2600.gui`; `guishopbg.pfb` -> `GUI/ui2600/gui/ui2602.gui` + the wall model above;
  `guishopbuy.pfb` -> `ui2610.gui`; sell / customize / recipe -> `ui2620`, `ui2630`, `ui2640`.
- `[inferred-static]` (names in the list): the shop's GUI pictures are `gui/ui2600/tex/ui2600_00_iam.tex`,
  `ui2600_01_iam.tex`, `ui2600_02_iam.tex`, `ui2602_iam.tex`, `ui2610_iam.tex` (GUI atlases; what is on each was not
  looked at, and a GUI atlas on a world material's colour map is untried).
- The wall's own textures `[measured, named in its mdf2]`: `Environment/Textures/sm84_176_Menu_A_NRRC.tex`,
  `_A_LYMO.tex`, `_B_ALBD.tex` (the ornaments' colour), `_B_NRRC.tex`, `_B_ATOS.tex`, `_B_OCC.tex`, `_C_NRRC.tex`,
  `_C_LYMO.tex`, `_C_ATOS.tex`; the cloth is a library carpet
  (`MaterialLibrary/Megascans/Custom/surface/fabric_carpet_pgphslp/MS_pgphslp_ALBD.tex`), the card a library plain
  fabric (`.../fabric_plain_sbdkmxp0/MS_sbdkmxp_ALBD.tex`), each tinted by its `BaseColor`. So the dark red is a
  variable, not a picture; the old build's colours (`visceral_re8_emporium.lua:54-69`) were chosen by eye.
- Other Duke props by name `[inferred-static]`: `environment/props/resource/sm8x/sm84_202_dukebook/sm84_202_dukebook_00`
  (`.mesh` + `.mdf2`; pulled: a plain book 36.8 x 5.3 x 47.6, 2 materials), `sm3x/sm31_056_dukechair`,
  `sm8x/sm84_034_merchantcarriage`.

## 5. A third route we already own: our own model

The old build made and shipped its own models and material files (the GM 79's shells, note 2026-11-25b:
`tools/mdf_build_gm79_shells.py`, Blender + RE Mesh Editor, files in `natives/stm/visceral/`) `[reported]`. A tablet
with exactly the wanted shape and UVs could be made the same way. Its price: REFramework's loose-file loader must be on,
and today it is off (`re2_fw_config.txt`: `LooseFileLoader_Enabled=false`) `[measured]`. Not needed if 1 or 2 draws.

## 6. What T2 should check first (cheapest order)

1. Candidate 2 (the book: its own pair) proves "a second prop model draws from the pool at all".
2. Candidate 1 (cube + `st10_074_center_etc.mdf2`): `get_MaterialNum` 1 and a solid look = the pairing by name works;
   then `paint()` for the colour. If it works, the same file on `sphere_mediumpolygon.mesh` would be worth one look too.
3. Candidate 6 (the wall) on one more pool object, to see how it is lit away from the shop.
Each new model needs `step_ball`'s file-first wait (`FILE_LOAD_S`) and ready check, as the pool's header says.
