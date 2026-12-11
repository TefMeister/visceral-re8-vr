# 2026-12-11: the zone spheres built solid and coloured (RE8-114 closed, RE8-122 built, b221)

Build PC, `/lm` claim, Village on the OpenXR Simulator with the robot hands, "Village - Church" save; Tefa at the monitor
over RustDesk. Opus.

## Tefa's look at the depth fix (RE8-114)

- With the test console, `IgnoreDepth` switched off on `pl1000`, `pl1000HandR`, `pl1000HandL` and the gun
  (`ri3046_Inventory`); all four read true before, false after `[verified-live 2026-12-11, n=1]`. Picture: the ball now
  covers the lower gun and the hand inside it.
- Tefa: "6 that works great! 7 yes 8 all good": the ball swallows the parts inside it, rides the gun as one solid thing,
  nothing on hands, gun or body looks wrong `[reported 2026-12-11, Tefa]`. RE8-114 closed on his words.

## Built in: b221 (pool.cpp)

- **Solid against gun and hands:** while any pool ball shows, `depth_take()` switches `IgnoreDepth` off on the body
  (`ready::now().player`), the gun (`gun::now().object`) and both hands (looked up by name once a second), keeping a hold
  on each one it switched; when the last ball goes, each is put back and read back. Log, first run:
  "the body / the gun / the right hand / the left hand is drawn in the world while a sphere shows (over everything: yes
  -> no)" and "the last sphere went: 4 put back over everything (read back)", three rounds `[verified-live 2026-12-11, n=3]`.
- **One colour per part group (RE8-122, Tefa: "slides, bolts and pump handles are always same colour, drum the same
  colour ... mag, front grip, parts to be grouped by different colour spheres"):** `pool::Colour` (pool.h), one table
  `COLOURS` in pool.cpp: moving parts (slide, slide-left, bolt, pump) orange, magazine blue, front grip green, drum
  purple, magazine well teal, pouch / holsters yellow, hand-wall shapes grey. `leftgrip.cpp colour_of()` maps a zone's
  part to its group.
- **How the colour is made** `[verified-live 2026-12-11, probe then b221 log, n=3 balls]`: the test ball's material
  (`sm00_111_testball_00.mdf2`) has 25 variables, `BaseColor` (Float4, slot 1) among them, and 4 textures, the colour map
  `BaseMetalMap` slot 0. A BaseColor tint alone only colours the white half (red x blue = dark purple). The engine's
  `systems/rendering/NullWhite.tex` on `BaseMetalMap` makes the whole ball the tint; `Metallic` 0 and `Roughness` 0.6
  make it an even matte colour (metallic was dark with one bright spot in the dark room). The white texture is asked
  for with the ball's files, 2 s ahead (the same lesson as the material). Read back after each colour: the same.
- Pictures: magazine blue, slide orange, well teal. The well ball sits on the magazine's spot; teal and blue are told
  apart but close in a dark room: offered pink for the well.

## The app (enhanced-vr-presence)

- Tefa over RustDesk: right-drag to turn the fly camera did nothing, WASD worked. WASD is read by polling, the right-drag
  only through the low-level mouse hook. `Input.PollLook()` added: the right button held over the game, read by polling,
  the pointer's moves are the look, only while the hook has not taken the drag. Built, self-test OK, untried (F-357).
- "EVP keeps popping into focus": by design while FLY is on (`TakeFront()` every 6 ticks when the game is in front, so the
  game does not read the mouse raw and turn Ethan). Needs another way (F-358), not changed.

## My mistake: the robot's start landed on New Game

- `evp_start.bat` -> `robot_boot_slot.sh 1`: the main menu is New Game / Load Game / Continue (Continue lit); one flick
  too many picked New Game; the game started the prologue on Hardcore and autosaved over the Auto Save slot. The
  "Village - Church" slot save is untouched. Tefa: the old autosave is "not important".
- Fix written (F-356): the script copies the whole save folder to `D:\claude video game stuff\save-backups\village-robot-starts\`
  before every start. The menu steps are still blind; this session drove them one at a time with a picture after each.
- The textures-line wait in the start script found the PREVIOUS run's line at once on a relaunch (log not yet rewritten):
  it waited only its fixed 36 s. Harmless here, worth knowing.

## Installed

b221 (pool.cpp colours + the depth switch; test console out). Saved as `Zone spheres solid/v0.1.0-b221`.
