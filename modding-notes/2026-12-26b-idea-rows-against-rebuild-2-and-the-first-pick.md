# The idea rows RE8-284 to RE8-325 read against rebuild 2 (b317), and the first pick

2026-12-26, /pd, no game run, nothing installed. Asked by Tefa: "there are many ideas on the board and i need you to look
through them and see what fits the current build the best as a next step to implement and test out."

The idea pages (`ideas/chosen/`) were judged in October and November against the OLD build (b178). Rebuild 2 has since
rebuilt much of it, so every reload and gun-handling row was read again against `dev-archive/rebuild2/native/src`.
Everything below is `[inferred-static 2026-12-26]` from our own source and its header notes unless it says otherwise.

## 1. Already in rebuild 2: a robot check, then Tefa's word, closes them

| Row | What the idea asks | Where it is |
| --- | --- | --- |
| RE8-284 | the gun remembers it still needs racking after a swap | `rack.cpp`: what is owed is kept per gun id (`g_owed`, `g_kept`, `g_pump`) |
| RE8-288 | the right hand racks the rifle's bolt while the left holds the front | `boltright.cpp` (RE8-223; its feel is row RE8-272) |
| RE8-290 | an empty click on every trigger pull of an empty gun | `dryclick.cpp` (RE8-226). Our OWN click sound, not the game's: the page asks for the game's |
| RE8-299 | the trigger finger follows RT | `trigger.cpp` (RE8-209), and the "trigger pulled" pose spot in `handpose.cpp`. On / off only: the VR layer hands over no pull amount |
| RE8-287, middle part | the slide stays shut on a mid-magazine eject, one round left in the chamber | `reload.cpp take_rounds_out()`: one round stays in the gun |
| RE8-285, rules 4 and 5 | the slide locks back only after the last round; pulled and let go it runs home | `rack.cpp`: the game holds an empty gun's slide back itself; the rack gives the rounds |
| RE8-304, the frame | the hand changes pose by how deep it is in a zone | `approach.cpp` (RE8-153): the move per zone row exists, the poses are Tefa's to make |

## 2. Half there: a small, clear rest

| Row | Built | Missing |
| --- | --- | --- |
| RE8-285 / RE8-287 | (see section 4: built today) | the robot run; Tefa's choice about the pistol's two-handed zone |
| RE8-293 | the dropped magazine falls, lies on the floor, its rounds stay counted (`floormag.cpp`, `reload.cpp`) | the hand's swing carried into the throw (the bomb throw of RE8-262 has that sum), a landing sound |
| RE8-296 / RE8-292 | one shell per pouch grab, slid in by itself at the port (`shells.cpp`) | two in the hand, both pushed in one after the other by themselves (Tefa 2026-12-26: "no LT presses") |
| RE8-286 | the magazine by hand on every magazine gun; the hand docks under it (`reload.cpp`, zones PASS on every gun, 2026-12-26 table) | on long guns the release by LG + LT at the magazine instead of B; B then only on pistols |
| RE8-297 | the stages are known (`partmove.cpp`, `reload::state_code()`), pose spots per stage exist | poses per bolt stage: Tefa's posing |
| RE8-320 | frame times in the mod's log, the collector shelves every run | memory, load and temperature beside it, per run |

## 3. Wait for something else first

- RE8-295 (smoothing down with two hands on a pistol), RE8-301 (accuracy from the hold): both need the hand smoothing
  port (RE8-227) and the accuracy port (RE8-230), and both need a pistol that CAN be held in two hands (section 4).
- RE8-300, RE8-302, RE8-303, RE8-305, RE8-291, RE8-289, RE8-294: each a job of its own; RE8-291 and RE8-288's family are
  `MODEL: FABLE` on their pages.
- RE8-307 to RE8-311, RE8-315, RE8-317, RE8-318, RE8-321, RE8-322: none read against the game yet; each starts with a look
  at the running game, not with code.
- RE8-312, RE8-313, RE8-314, RE8-316, RE8-319: Tefa 2026-12-26: already being done or already works.

## 4. The pick, and what was found on the way

**A pistol cannot be held in two hands in rebuild 2.** `leftgrip.cpp zone_of()`: the two-handed grip zone exists only
on long guns; on pistols it is off unless `zones.json` switches it on for that gun by name. Tefa switched it off on the
LEMI on 2026-12-01 ("so only hand on mag remains", gripdata.txt line 11), in the first mechanics pass; the LEMI's kept
two-handed hold from b178 is still in `gripdata.txt`. Four chosen ideas (RE8-285, RE8-287, RE8-295, RE8-301) and the
port RE8-230 all speak of two hands on a pistol. So that zone is the hub, and whether it comes back is Tefa's choice
(asked 2026-12-26).

**Built today (RE8-285 + RE8-287), not installed, never run in the game:**
- `native/src/griprules.h`: a pistol's two-handed grip may be TAKEN only with its magazine in and no rack due; a grip
  already held stays until LG is let go. Long guns and every other part are left alone. Switch `griprules` in off.txt.
- `leftgrip.cpp pose()`: asks the rule before a fresh take; one log line per refusal.
- `native/tests/gripruletest.cpp`: 26 checks, in `tools/build.sh`. `[compile-verified 2026-12-26]`; every test of the
  build passes. With no pistol grip zone switched on the rule changes nothing in play.

**The robot run that proves it (one /lm, pretend headset, `robot_boot_slot.sh church-lemi`):** a test copy of
`zones.json` with the LEMI's `grip` zone on (Tefa's file put back byte for byte afterwards); then
1. magazine in, not dry: the palm into the grip zone, LG: docks (control);
2. B with the left hand free, the palm into the grip zone, LG: NOT taken, the log says "no magazine in the pistol";
3. two hands on, B: the hand stays; LG up, LG again: not taken; a new magazine in: taken again;
4. shot dry, a new magazine in: not taken ("wants its rack first"); racked: taken.
What is NOT established: which zone wins near the pistol's butt when both the magazine zone and the two-handed zone are
live (the nearest-centre rule decides; on the LEMI they sit about a hand apart and may need Tefa's tuning in the Grip
Zones tab). If case 1 fails, the fault is the zone's place, not the rule.

## 5. The order proposed after this

1. The two faults of the saved prompt that stand in the way of any hand-on-pistol test: F-691 (the hand wall pushes
   the palm off the LEMI's and M1911's magazine zones), F-693's mod half.
2. This build's robot run (section 4), with the robot checks that close section 1's rows in the same run.
3. Tefa's answers of 2026-12-25, still unbuilt: RE8-270, RE8-275, RE8-220, RE8-268.
4. RE8-296 (two shells, pushed in by themselves), then RE8-286 (long-gun magazines by LG + LT), then RE8-293's throw.
5. The ports RE8-227 and RE8-230, which RE8-295 and RE8-301 then ride on.

## 6. The same afternoon: Tefa turned the rule round, and b318 was built and run (/lm, pretend headset)

Section 4's rule came from the October idea pages. Shown the test, Tefa, 2026-12-26: "sorry i think that is the old way - i
need LG to grip the mag when it's in the gun, regardless of the racking status, so even when the slide is half way pulled
back, the bottom of the mag can still be gripped as long as it is in the weapon chamber"; then: "if the old two handed grip
can be used ONLY when no mag is in the gun, please use that".

**As built (b318; build library number b312 of feature RE8-285):**
- magazine IN: the left hand takes the magazine's bottom. The rack and the slide decide nothing. The two-handed zone is not
  even measured (`leftgrip.cpp nearest()`), so it can never be "nearer" than the magazine.
- magazine OUT: the magazine zone cannot be taken (as before), and the old two-handed grip takes its place, on a pistol
  that has a kept two-handed hold in `gripdata.txt`. Today that is the LEMI alone.
- a two-handed grip held while a magazine goes in stays until LG is let go (rule-tested only: the robot's one left hand
  cannot do both).
- `griprules.h` holds the rule (20 no-game checks); switch `griprules` in off.txt gives a pistol no two-handed grip at all,
  as from 2026-12-01 until today. No tuning file of Tefa's is changed: the zone's size (7 cm) is a named number in the header
  unless `zones.json` gives the gun's `grip` row its own.

**Seen** `[verified-live 2026-12-26, simulator, robot hands, hand wall off, n=1 each]`, `tools/sim/gripround.py`:
- magazine in: the rows are slide, slide-left, magazine, well; the palm wakes the magazine at its edge, LG docks on it.
- B, the magazine falls: the two-handed row appears; the palm wakes it 0.2 cm inside its edge, LG docks (dock 1), LG up frees.
- a fresh magazine in: the two-handed row is gone; LG at its old place takes nothing; the log says the hold is the magazine's bottom.
- shot dry, a fresh magazine in, the rack due, the slide at 0.67 of its travel: LG docks on the magazine (dock 4) with the rack still due.
- RE8-284: a rack due on the LEMI, the M1911 into the hand, the LEMI back: still due (kept 10) `[n=2 today]`.
- `reloadsuite.sh short`: 15 of 15, from a fresh start with the hand wall on. Tefa's zones.json and both learned-hold files:
  the same checksums before and after.

**Not established:** how the two-handed hold LOOKS and feels (never worn; the hold is b178's of 2026-10-25); the same with the
hand wall ON (F-691 pushes the palm off the zones beside the right hand); the other pistols (no kept hold, so no zone); the
magazine's row stays listed (and its sphere drawn) with the magazine out, as before this build, though it cannot be taken.
A first run the same hour, before the turn-round and after my own test had left a rack due, showed four suite lines failing:
leftovers of the test order, gone from a fresh start.

**The reader** (one background helper, read-only) wrote `engine-research/inbox/2026-12-26-reader-re8-296-two-shells-plan.md`:
two shells per pouch grab need one more drawable copy per shotgun in the pool (44 -> 48), a between-state in shells.cpp, and
nothing in rack.cpp `[inferred-static, the reader's]`. Not acted on yet.
