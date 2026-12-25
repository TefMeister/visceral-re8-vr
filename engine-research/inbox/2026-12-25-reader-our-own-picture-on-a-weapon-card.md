# 2026-12-25 reader: a picture of our own on a weapon card (RE8-246 T3)

Written by the background reader of the 2026-12-25 live session. Builds on the two reader notes of 2026-12-22 (tablets groundwork; flat models).
No game was run, nothing was written to the game folder, nothing under `dev-archive/` changed. Tags: `[measured]` = read today out of the installed
game's own files; `[verified-numerically]` = our files, read back and checked; `[reported]` = another note or a public page says it;
`[inferred-static]` = read in code; `[hypothesis]` = my guess. **No card of ours has been drawn in the game yet.**

## 0. Short answers

1. **Files:** a picture is `.tex.30`, a material `.mdf2.19`, a model `.mesh.2101050001` `[measured]`. They lie in `natives/stm/visceral/`; code and
   `tablets.txt` say `visceral/<name>.mdf2` (no `natives/stm/`, no number). REFramework's loader must be on (`settings.txt` has it).
2. **Writer: there is one now.** RE Mesh Editor's converter (Blender's add-on folder, already here) makes the compressed picture; my script writes the
   `.tex.30` around it and the `.mdf2.19` beside it. Put back together from its own data, one of the game's pictures (2048 x 2048, 5,592,568 bytes) came
   out **byte for byte the same** `[verified-numerically, n=1]`.
3. **Smallest set: two small files per card and no model of ours.** The game's own flat square `vfx/mesh/mesh_primitive/plane.mesh` is the card.
   Knife, LEMI, M1897, an empty card and the back sheet = 10 files. **All ten are built** (section 4).
4. **The dark-room question has an answer in the game's own files:** a material that glows by its picture (`Env_Emissive.mmtr`). Used here.
5. **Swapping at run time: yes, the call exists and works for the game's pictures; for one of ours it is unproven** (section 5). I advise not to need it.
6. **The one real risk:** in RE2 a picture of our own did not show, three tries out of three, cause never found (F-330). Section 6 is how one run tells.

## 1. The picture file, measured on the game's own

- Header, 40 bytes: `TEX\0`, version 30, width, height, depth 1, one image, 16 x the number of sizes, format, -1, 0, **two flag bytes at 0x1C and
  0x1D**, zeros. Then 16 bytes per size (place, bytes per row, bytes), then the data `[measured]`.
- **Bit 0 of the flag at 0x1C = "a big twin of this picture lies under `streaming/`".** Checked on every picture any material names: 16,136 with the
  bit, all with a twin; 525 without, none with one; no exception `[measured, n=16,661]`. **Ours must have it off**, as the converter also writes it.
- Pictures without a twin go up to 4096 x 4096, and the closest to ours (`dish_albd.tex`: 2048 x 2048, BC7 sRGB) has flags `0x00 0x05`. Same here `[measured]`.
- The smaller sizes stop at 8 x 8 (1024 has 8 sizes, 2048 has 9). The converter alone goes on to 1 x 1 (11 sizes); my script stops where the game does `[measured]`.
- Only 11 of the 16,661 are not a power of two, and the ones I looked at have a single size `[measured, 4 looked at]`. So the card's 3 : 4 picture is squeezed into 1024 x 1024 and the
  `size` line gives the shape back. 1.4 MB a card.

## 2. The model: the game's flat square, not the parchment

| | `plane.mesh` | the parchment (`sm91_166_villagememo_00.mesh`, T2's) |
| --- | --- | --- |
| shape | 1 x 1 m, 2 triangles, faces +z, one-sided | 46.7 x 60.6 cm, 28 triangles, lies flat (turn 90 0 0) |
| the picture on it | the whole picture, upright, not mirrored | only the part 0.005 to 0.75 across, 0.006 to 1.0 down |
| material name it asks for | `lambert1` | `sm91_182_VillageMemo_Mat__Env_Default_AlphaTest_v2` |
| drawn by the pool | never tried | yes (T2) |

`[measured]`, but for "upright": worked out from the UVs, and the same sum gives the parchment the way it stands in T2's picture (writing upright, its cut
corner up right). That cut corner is in the picture's see-through mask, not in the model, so our own material on the parchment gives a full rectangle too:
it is the way back if the square does not draw.

A model and its material file must name the same material `[reported, note 2026-11-25b]`. Since the material file is ours, we just call it `lambert1`; the
engine's name number comes out equal to the game's own `lambert1` files (2241156727) `[verified-numerically]`.

## 3. The material: one that can be read in the dark

T2 found the parchment nearly black in a dark room, with no glow setting in its material. I read all 5,435 material files of the installed game (249
shaders) `[measured]`:

- **`MasterMaterial/Master/Env_Emissive.mmtr`** (159 uses): three picture slots, `BaseMetalMap`, `NormalRoughnessMap`, `EmissiveMap`, and the settings `BaseColor`,
  `EmissiveColor`, `EmissiveIntensity`, `EmissiveRate`, `Metallic`, `Roughness`. **The game does with it just what we want:** its ghost plate
  (`sm91_217_GhostPlate`) has the same picture in the colour slot and in the glow slot, intensity 25. Lamps use 10 to 100.
- `Env_Default_v2_Emissive.mmtr` (46 uses) is the parchment's own shader plus `Emissive_Enable` / `Emissive_Intensity`: second choice, six slots.
- `Env_Emissive` has no setting for "show only this part of the picture", so one big sheet with all the cards on it would need a model per card: not worth it.

**What intensity looks right is not known**; the number works together with the game's own exposure `[hypothesis]`. Built at 1.0, with trial files at 0, 5 and 25.
**The lit card** then needs no second piece: the same card with a higher `EmissiveIntensity`, through the pool's `set_material_float` (proven on the spheres).

## 4. What is built, in `~/github-backups/staging/visceral-re8-vr/reader-2026-12-25/cards/` (not committed)

- `card_pictures.py`: the approved mock-up's own paper, frame and ink, one picture per card. `card_files.py`: picture -> `.tex.30` + `.mdf2.19`, reads both back.
- `built/`: `card_knife`, `card_lemi`, `card_m1897`, `card_empty`, `card_sheet` (the back sheet, "What will it be, Ethan?"): `.tex.30` + `.mdf2.19` each, all OK:
  the picture read back out of the game file is 0.2 to 0.4 of 255 off on average, 16 at most `[verified-numerically]`. Overview: `look-read-back-from-the-game-files.png`.
- `built/t_*`: files for the first test only (section 6). `tablets-test.txt`: the lines for `tablets.txt`. `read-only-scans/`: the three scripts behind section 1 and 3.
- The template is a one-material `Env_Emissive` file of the game, pulled by its hash (`byhash.py`, `8da73616:7d78a8a1`; I do not have its name). As with the GM 79's files, only its
  settings and the name of one blank picture are in ours; no picture of the game is.

**On the cards: frame, weapon, name. Not on them: rounds and holster spot.** The mock-up shows "10 + 30, Right shoulder"; those change in play and a picture cannot. The spot
is told by the card's corner. The rounds would need ten digit cards or be left out: **a question for Tefa.**

A new weapon = one drawn picture in `tools/art/cards/`, one word in `card_pictures.py`, and its two files. Drawn so far: three.

## 5. In the code: one piece per weapon, no swapping

- `poolshow` gives all four tablets one model today (`model_of`), so T3 needs a model per piece. A weapon sits in one slot at a time, so the simplest is **one piece per card,
  made the first time it is needed and kept**, and `tablets.cpp` asks for the four that are in the slots (`want_panels` for those four, ahead of the hold). A slot that changes then
  just shows another piece. This stays inside every pool rule (material set once, never destroyed).
- Which weapon has which card: `holsters::slot_weapon(s)` gives the item number, and "tablets: opened" logs all four. Lines `card <number> <name>` in `tablets.txt` would let a card be added without a build.
- The swap, if wanted later: `via.render.Mesh.setMaterialTexture(material, slot, holder)`, as `paint()` does with NullWhite; the picture asked for 2 s ahead like every file; here
  BOTH `BaseMetalMap` and `EmissiveMap`. RE2 needed `Mesh.updatableMaterial()` before it `[reported, verified-live there n=1, with the game's own pictures]`. Whether a card can be swapped
  many times is not known. It would save the small `.mdf2` files only (2 KB each).
- Installing: `models/cards/` in the project and a `files.txt` line per file (`... natives/stm/visceral/card_lemi.tex.30`).

## 6. The risk, and the one run that settles it (no build needed)

`[reported]` RE2, 2026-11-10, F-330: a page picture of ours, 2048 x 2048, was handed over with the swap call; the old picture stayed, 3 of 3. Its header was cleared of blame there. What was
different from this plan: it came in by the swap, not through a material file; two tries stood in for pictures that have a twin; the resource was swapped in as soon as it was asked for. Which of these it was is not known `[hypothesis]`.
Also `[reported]`: RE2's bracelets had our own pictures through our own material file and drew grey; that file was blamed (the writer cannot change how many materials a file
holds). Ours keeps the template's one material and only changes names and numbers.
For our side: 4K skin pictures from the same converter did show in RE2 `[reported, verified-live n=1]`, and public modding pages say a picture needs no `streaming/` copy `[reported]`.

The loader itself takes any file that exists on disk, under any name `[inferred-static, its source at the installed commit]`. **It remembers "not there" from the first ask on, so the files
must be in the folder before the game starts.**

1. Before the start: `built/*` into `natives/stm/visceral/`, and in the REFramework config `LooseFileLoader_Enabled=true` (it is false in the game folder today `[measured]`) and, for this run, `LooseFileLoader_LogLooseFiles=true`.
2. In play, the lines of `tablets-test.txt` into the game folder's `tablets.txt` (`show 1`: no B needed). Then only the `mat` line changes; the pieces are made again in about 3 s:

| `mat` | seen | means |
| --- | --- | --- |
| `visceral/card_lemi.mdf2` | the LEMI card, upright | done: T3 is only the code of section 5 |
| the same | orange and white squares | the material was not taken: name or file |
| the same | a blank or grey card | our picture is refused: next line |
| `visceral/t_plane_gamepic.mdf2` | the old parchment's drawing | square and material are right, so it IS our `.tex` (then F-330 is the same fault) |
| the same | nothing at all | the square does not draw: `mesh` / `size` / `turn` back to T2's and `mat visceral/t_memo_ourpic.mdf2` |
| `visceral/t_lemi_glow0`, `glow5`, `glow25` `.mdf2` | the same card, darker to brighter | which intensity to use, in a dark room and outside |

`reframework_loose_files.txt` beside the game says which of our files were found: `card_lemi.tex.30` missing there while the `.mdf2` is listed = the material never asked for the picture.

Public pages read: Havens-Night's RE Engine modding wiki (Textures, Troubleshooting, Custom-Texture-Setup-Guide) and residentevilmodding.boards.net thread 12573. Credit: NSACloud (RE Mesh Editor), Ekey (the archive format), praydog (REFramework).
