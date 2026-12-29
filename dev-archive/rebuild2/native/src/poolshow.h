// poolshow.h -- rebuild 2 (2026-12-22, RE8-246 step T2): THE POOL'S SHOW PIECES: flat panels made from a model of the
// game's own files (the weapon tablets, their lit frames, the square backdrop) and, from step T3, whole-gun copies.
//
// The pool's rules hold here as in pool.cpp (pool.h, rule 4): made only in steady play, one making step at a time, on
// the main thread at UpdateBehavior pre; a model's FILE is asked for first and goes on a part only FILE_LOAD_S later; a
// material is set ONCE per object; made once, then only shown, hidden and moved; never destroyed (a part that never
// became ready is the one exception); when the scene goes the holds are let go and the pieces are made again on ask.
//
// Which model a panel is comes from tablets.txt in the data folder (read again within a second of a change), so a
// model can be tried in a running game:
//     mesh <path of a .mesh>          the tablet's model          mat <path of an .mdf2>  (or none: the model's bare look)
//     backmesh <path> / backmat <path>    the backdrop's (falls back to the tablet's)
// STEP T3 (2026-12-25): A CARD PER WEAPON. Two more kinds of line give each weapon its own card, a flat square with our own picture
// (the game's vfx/mesh/mesh_primitive/plane.mesh and visceral/card_<name>.mdf2 + .tex; tools/art says how they are made):
//     cardmesh <path of a .mesh>      the cards' model (no line: no cards, the tablet's model for every weapon, as T2)
//     card<item number> <name>        that weapon's card, for example  card97158149 lemi
// A card is made the first time its weapon is in a quick slot and kept (no picture is ever swapped on a piece); the tablet's own
// model then stands for an empty slot.
// The two spent shells are our own models (b178's, from the game's case: dev-archive/native/tools/blender/build_gm79_spent_shell.py),
// loose files under natives/stm/visceral: they need REFramework's loose-file loader on (tools/settings.txt).
// A changed path lets the old pieces go (hidden, left to the scene) and makes new ones: a test-run convenience.
// Switch "tablets" in off.txt (the shells stay). [verified-live 2026-12-25, simulator, robot; note 2026-12-24c]
#pragma once
#include "base.h"

#include <bitset>
#include <string>

namespace vr8::poolshow {

constexpr int CARDS = 24;                                                    // different weapons with a card in one run (the game has 22)
constexpr int NUMBERS = 8;                                                   // cards that show a number at once
constexpr int OPTIONS = 29;                                                  // RE8-234 (options.cpp): 8 lines of the list, 7 strips, 7 bars, 7 knobs or marks
enum Panel : int { BACKDROP = 0, TABLET_FIRST = 1, PANELS = 5,               // the sheet behind, four tablets (T4 lights a tablet by moving it)
                   SHELL_EXPLOSIVE = PANELS, SHELL_FLASH,                    // 2026-12-25 (RE8-224): the GM 79's spent shell, gold or blue band
                   CARD_FIRST, NUMBERS_FIRST = CARD_FIRST + CARDS,           // T3: a weapon's own card; its ammo in digits (cardnums.h)
                   MORE_FIRST = NUMBERS_FIRST + NUMBERS,                     // RE8-270: the pieces of cards 5 to 8 (more())
                   OPTIONS_SHEET = MORE_FIRST + 4,                           // 2026-12-29 (RE8-234): the VR options screen: its sheet, then its plates: all
                   OPTIONS_FIRST,                                            // of ONE model, each piece shows one of its parts (options.h)
                   PIECES = OPTIONS_FIRST + OPTIONS };

void frame();                 // UpdateBehavior pre, after pool::frame(): the settings file, the making steps, show / hide
void pose();                  // PrepareRendering post, before jointwriter::flush(): the places
void want_panels(int first, int count);   // asked every frame they may be needed soon: made ahead of the first show
// 2026-12-25 (RE8-270): piece MORE_FIRST + i (0..3) with that weapon's card on it, a plain tablet when it has none: a second piece of the same
// picture, for a card that may stand beside the first one. Which piece it is
int more(int i, uint32_t weapon);
int card(uint32_t weapon);     // the piece that is this weapon's card, -1 = it has none (tablets.txt names none)
bool panel_ready(int index);
bool panel_shown(int index);   // asked on the last frame too: it is drawn on this one
// asked every frame the panel should show: its middle and turn in the world, its size as the model's own scale
void panel(int index, const Vec3& at, const Quat& turn, const Vec3& scale);
// 2026-12-25 (RE8-246, cardnums.cpp): which mesh parts of a piece are drawn, by the numbers written in its model; UpdateBehavior pre
using PartSet = std::bitset<96>;
void parts(int index, const PartSet& on);
// one line of tablets.txt by its first word ("" when the file has none); numbers(key, out, n) reads up to n floats of it
const std::string& setting(const char* key);
int numbers(const char* key, float* out, int n);
std::string state_json();     // ,"poolshow":{...}

} // namespace vr8::poolshow
