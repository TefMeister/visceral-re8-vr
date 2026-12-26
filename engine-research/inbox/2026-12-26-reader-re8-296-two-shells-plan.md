# RE8-296 (with RE8-292's shell part): two shells per pouch grab, both go in by themselves — reader's plan

From: the background reader of the live session, 2026-12-26. Read only: no game run, nothing built, nothing measured.
For: the modding lane (rebuild 2). Create-only inbox file.

What Tefa asked for (ideas/chosen, RE8-296, his line of 2026-12-26): *"no LT presses, automatically loads 2 shells with
hand animated to push in the shells"*. One pouch grab takes TWO shells (one if only one is carried, or the gun has room
for only one). At the port both go in one after the other by themselves. Standing rule: once ammo is in the loading
zone, the loading finishes by itself whether or not the left grip (LG) is still held.

Paths below are inside `dev-archive/rebuild2/native/src/` unless they say otherwise. Every claim is tagged. Nearly all
are `[inferred-static]` (read from the code as it stands in the clone on 2026-12-26); guesses are `[hypothesis]`.

---

## 1. How the one-shell flow works today

**Which guns.** A "shotgun" for this part is a gun whose table row says reload ROUND and pump: the W870 TAC (2 rows)
and the M1897 (3 rows) — `shells.cpp:67-70`, `gun.cpp:41-45`. `[inferred-static]`

**The state.** Three states: NONE, HAND, SLIDE (`shells.cpp:37-38`). There is no count of shells in the hand: HAND means
exactly one. `g_pending` (`shells.cpp:42`) counts rounds asked of the game and not yet answered. `[inferred-static]`

**Step by step:**

1. **Each game frame** (`shells::frame()`, `shells.cpp:149`; called from `plugin.cpp:149`). If the part is switched off
   or the gun in hand is not a pump shotgun, everything resets to NONE (`shells.cpp:150-154`). `[inferred-static]`
2. **The pouch.** The left controller's distance to the pouch spot is tracked; inside its radius = in the pouch, leaving
   needs 1.2 x the radius (`shells.cpp:137-146`, `POUCH_LEAVE_K` at `:35`). `[inferred-static]`
3. **The take.** LG pressed in the pouch (or LG already held when the hand comes in), state NONE, the left hand not
   docked on a gun part, no screen open (`shells.cpp:160-162`). Then: nothing carried = refused (`:164`); gun full,
   counting what is already on its way (`loaded + g_pending >= cap`) = refused (`:165`); else state HAND, `g_taken`
   +1 (`:166`). Nothing is taken from the carried rounds yet. `[inferred-static]`
4. **LG let go in HAND** = the shell goes back, state NONE, nothing was spent (`shells.cpp:168`). This is the ONLY place
   LG ends anything: a shell already sliding (SLIDE) is not stopped by letting go. The standing rule already holds for
   one shell. `[inferred-static]`
5. **Drawing the shell in the hand** (`shells::pose()`, `shells.cpp:184`; `plugin.cpp:190`, before the pool places
   things). The shell's base sits on the thumb's tip, its nose points at the middle of the index and middle tips, read
   from those fingers' last two joints (`shells.cpp:194-217`); the ten numbers of `shells.txt` shift and roll it
   (`:30-31`). The drawn thing is the pool's copy of the gun's own mesh with only the shell in reach
   (`pool::mag_copy(...)`, `shells.cpp:260`). `[inferred-static]`
6. **Reaching the port.** The port is the gun's own shell joint at rest ("Bullet" on the M1897,
   "ShotgunCartridge_FK_0" on the W870, `gun.h:48`); on a gun that has a "LoadingGate_FK_0" joint (the W870) the port's
   PLACE is that joint, the turn stays the shell joint's (`shells.cpp:134`, `:191-193`). When the shell's middle is
   within the port's reach (5 cm by default), state SLIDE; the slide's start time, the shell's pose and the left hand's
   IK target are remembered, all in WORLD numbers (`shells.cpp:218-226`). `[inferred-static]`
7. **The slide** (0.45 s by default). First 60 % of the time: the shell moves from where it was onto the port and turns
   to the port's turn. Last 40 %: it goes 6.5 cm along the barrel into the tube (`shells.cpp:228-233`). The hand rides
   the shell rigidly (as one piece) onto the port and then only 3 cm of the way in, so the thumb stops at the port's
   mouth (`shells.cpp:234-248`); it is asked of the joint writer as owner Reload (`:246`), which outranks the grip.
   `[inferred-static]`
8. **The round.** When the slide's time is up: state NONE, `g_pending` +1, ONE request through the gate
   (`shells.cpp:169-181`): the game's own reload of 1 round from the carried ones (`ammo::load_from_carried(1)`,
   `:173`, `ammo.h:27`), the counter told, a buzz in both hands, the "round in" sound, a log line. `[inferred-static]`
9. **The hand goes back** to the controller over 0.15 s (`RETURN_S`, `shells.cpp:32`, `:250-259`). `[inferred-static]`
10. **The pump.** `rack.cpp` does not hear from shells.cpp at all. It counts the gun's rounds frame to frame
    (`rack.cpp:78-94`): a count that goes from 0 to more than 0 is "the first round into an empty gun" and makes the
    pump due once (`first_in`, `rack.cpp:85-91`); fire is blocked until the pump is worked (`rack.cpp:109`).
    `[inferred-static]`; the pump rule as a whole carries `[verified-live 2026-12-25, simulator]` in `rack.h:25`.
11. **Fingers.** While a shell is in the hand or sliding (`shells::in_hand()`, `shells.cpp:263`) the left hand's pose
    spot is "shell in hand", falling back to "magazine in hand" (`handpose.cpp:158`); the finger collision closes the
    fingers onto the shell as a tube 19 mm x 65 mm (`shells.cpp:266-271`, `fingerwall.cpp:535-538`, `:551`, `:554`).
    `[inferred-static]`

**The pool's copies today** (`pool.cpp`). A copy is one extra object carrying the gun's own mesh, its Body joint 100 m
away, one joint written where the thing should be (`pool.cpp:651-659`). Each gun can have copy "which 0" (the hand's:
the spare magazine, or for a shotgun THE shell) and "which 1" (the magazine lying on the floor) — `pool.h:91-93`,
`pool.cpp:138`, `:459-461`. Who asks:
- which 0: `reload.cpp:498` (magazine guns) and `shells.cpp:188` (shotguns);
- which 1: only `floormag.cpp:125`, and only for MAGAZINE guns. A shotgun never has a which-1 copy. `[inferred-static]`

On a shotgun's copy the written joint is the shell joint (`pool.cpp:505-506`) and only the shell's mesh part shows
(W870: part 50; M1897: part 0, the whole gun, hidden by the far-away Body — `pool.cpp:435-440`). `[inferred-static]`

**So: a shotgun has exactly ONE drawable shell today.** One copy = one shell joint = one shell. The old build said the
same in words ("the gun has ONE loose shell joint", `dev-archive/native/src/bridge.h:123`) and drew its second shell
with a second copy of the gun (`dev-archive/native/lua/visceral_re8_shell2.lua`). `[inferred-static]`

---

## 2. The smallest change that gives two shells

### 2a. Where the count lives

In `shells.cpp`, beside the state: two small numbers.
- `g_n` — shells in the hand now (0, 1 or 2), set at the take.
- `g_i` — which of them is going in (0 = first, 1 = second), used only from the port on.

The take (`shells.cpp:162-167`) asks the rule header (section 3) how many: `min(2, carried - pending, room - pending)`,
where room = capacity - loaded. `g_taken` then counts shells, not grabs (add a `grabs` counter so tests can tell).
`[inferred-static]` that this is the only place a take is decided.

### 2b. The pool: a second copy must be ADDED (two small edits)

There is no free second copy for a shotgun. What must change in `pool.cpp`: `[inferred-static]`

1. **A third kind of copy, "which 2" = the second shell.** `want_mag_copy(2)` needs its own "wanted" frame stamp
   (`pool.cpp:141`, `:619`) and `step_copy` must pick it after the hand's copy is ready (`pool.cpp:474-475`, the same
   way it picks the floor copy today). Everything after that is already per-`which` (`copy_for`, the takeover after a
   load at `:468-472`, show/hide at `:559-564`, placing at `:651-659`, the shell-part look at `:435-440`).
   A shortcut exists — shells.cpp could simply ask for which 1, because a shotgun never uses it — and from the code it
   looks as if it would work with no pool edit at all. I do not recommend it: which 1 means "lies on the floor and
   stays drawn with another gun in hand" (`pool.cpp:561`), and the next person reading will be misled.
2. **`COPIES` 44 -> 48** (`pool.cpp:42`). The comment there says the whole gun table needs 41. Counted from the table:
   18 magazine guns x 2 copies + 5 shotguns x 1 = 41 (`gun.cpp:22-45`). A second shell copy for each of the 5 shotguns
   makes 46, which is over 44. This is the same fault as 2026-12-23 ("from the fourth gun on nothing was drawn"), so it
   needs fixing in the same change.

The copy is made by the pool, in the background of play, one step a frame, never at the moment of the grab — rule 4
holds. `shells::pose()` asks `want_mag_copy(2)` every frame next to its existing ask (`shells.cpp:188`).
If the second copy is not ready yet (`mag_copy_ready(2)` false), take two anyway and draw one: the count must not depend
on a drawing. `[hypothesis]` that this reads acceptably for the first seconds after a gun is first drawn.

### 2c. The sequence at the port, with numbers as named settings

New state between the two slides; keep the names plain: NONE, HAND, SLIDE, BETWEEN.

| setting (shells.txt, numbers 11-14, fallbacks in code) | proposed | meaning |
| --- | --- | --- |
| `PER_GRAB` (a constant, not a file number) | 2 | most shells one grab takes |
| `SLIDE_S` (exists, number 8) | 0.45 s | one shell from the fingers into the tube |
| `BETWEEN_S` (new) | 0.25 s | the hand comes back out and the second shell moves under the thumb |
| `SECOND_X/Y/Z_CM` (new, three numbers) | 0, 2.1, 0 | where the second shell lies beside the first in the hand, in the first shell's own axes (2.1 cm = one shell's width plus 2 mm) |
| `RETURN_S` (exists, a constant) | 0.15 s | the hand back to the controller at the very end |

Two shells take 0.45 + 0.25 + 0.45 = 1.15 s, then 0.15 s back to the controller. All four values are first guesses for
Tefa to judge in the headset. `[hypothesis]`

`shells.txt` is read as "nine or more numbers" today (`shells.cpp:93`), so a file with the old ten keeps working and
the new ones fall back. `[inferred-static]`

**Timeline** (t = 0 when the first shell comes within the port's reach):

- `0 .. SLIDE_S` — SLIDE, shell 1, exactly today's path. Shell 2 rides the hand rigidly at its side place.
- at `SLIDE_S` — round 1 asked through the gate (today's request, unchanged). Shell 1's drawing stops.
- `SLIDE_S .. SLIDE_S + BETWEEN_S` — BETWEEN. Checked first: is there still a shell to go, room in the gun, a round
  carried, the same gun? If not, the sequence ends here and the hand returns.
- `SLIDE_S + BETWEEN_S .. 2 x SLIDE_S + BETWEEN_S` — SLIDE, shell 2, the same path function.
- at the end — round 2 asked through the gate, state NONE, the hand returns over `RETURN_S`.

One gate request per shell, each at its own slide's end, so the counter, the buzz and the "round in" sound tick twice,
and nothing is asked "to be safe" (rule 5). `[inferred-static]` that the gate allows this: `gate.h:8`, one ask each.

### 2d. What the hand does between them

During the whole sequence the hand is NOT on the controller: it is asked of the joint writer as owner Reload every
frame, as today's slide does (`shells.cpp:246`). So it does not matter where the controller goes or whether LG is held.

- Slide 1: as today — rides the shell onto the port, follows 3 cm in, thumb stops at the mouth.
- BETWEEN: the hand eases (smoothstep, as elsewhere in this file) from where slide 1 left it back to **the place it had
  at the start of slide 1, measured against the port** — a short pull back out of the port. At the same time shell 2
  eases, in the hand's own frame, from its side place to the place shell 1 had under the thumb.
- Slide 2: identical to slide 1, started from that pose.

**One thing to change while in there:** today the slide's start poses are kept in WORLD numbers (`shells.cpp:222-223`)
and used for 0.45 s. Over 1.15 s a moving gun would leave them behind. Keep them **relative to the port** (the port's
place and turn are read fresh every frame at `shells.cpp:191-193`): hand-at-start against the port, shell 1 against the
hand, shell 2 against the hand. Then the whole sequence rides the gun. `[inferred-static]` for what is stored today;
`[hypothesis]` that the port-relative version looks right.

**Do not place shell 2 from the fingertips during the sequence.** In HAND the shell is placed from finger joints read
before the arm is solved again (`shells.cpp:194-217`); `gunrounds.h:29-31` says in words that such a read shows the
hand where it was solved for (the controller), not where it is asked to be this frame. That is fine while the hand IS
on the controller (HAND), and wrong once the hand is held at the port. Hand-relative poses captured at t = 0 avoid it.
`[inferred-static]` from that comment; not measured here.

**Fingers.** Poses are Tefa's. What the code should offer: one new spot name, "two shells in hand", used while two are
still in the hand, falling back to "shell in hand" and then "magazine in hand" (`handpose.cpp:158`). With no pose file
nothing changes. The finger collision keeps closing on ONE tube, the shell under the thumb (`shells::tube()`); adding
the second as a shape is possible later (`fingerwall.cpp:539` sizes its list for one extra, it would need two).
`[inferred-static]`

### 2e. The round count and the pump rule

- **Counts.** Nothing leaves the carried rounds at the grab; each shell is one `load_from_carried(1)` at its own slide's
  end, and the result is read back, not assumed (`shells.cpp:173-179`). Two shells = loaded +2, carried -2, in two
  steps about 0.7 s apart. The "full" check at the grab already counts rounds on their way (`g_pending`). `[inferred-static]`
- **Pump due, first shell into an empty gun.** `rack.cpp` needs NO change. It sees 0 -> 1 at the first shell: "the
  first round into an empty gun", pump due, once (`rack.cpp:85-91`). At 1 -> 2 none of its three cases match (not a
  shot, not first-in, not empty), so nothing more happens: one pump for both shells, still due after the second, fire
  blocked until worked (`rack.cpp:109`). Even if both rounds were ever seen in one frame (0 -> 2), `first_in` is still
  true. `[inferred-static]`
- **A gun that was not empty**: no pump due from loading, as today. A pump already due from a shot stays due. `[inferred-static]`
- **The second shell is re-checked before it starts** (room, carried, same gun). If the first request came back with
  "NO round went in", the second does not start. `[hypothesis]` that this is the wanted behaviour; it is the careful one.

### 2f. LG let go, and a gun swap

| moment | what happens | why |
| --- | --- | --- |
| LG let go with 2 (or 1) in hand, before the port | all go back to the pouch, nothing spent | today's rule, `shells.cpp:168`; nothing was taken yet |
| LG let go after the first shell reached the port (any time in the sequence) | nothing: both go in | the standing rule; the only LG check stays inside HAND |
| the controller pulled far away mid-sequence | nothing: the hand is held at the port until the end | owner Reload outranks the controller |
| gun swapped or put away in HAND | all go back, nothing spent | today's reset, `shells.cpp:150-154` |
| gun swapped mid-sequence | rounds already asked are in that gun; the shell not yet asked is NOT loaded and not spent; drawings stop | the reset clears the state; a round is only spent at its slide's end |
| a load, a death, a new scene mid-sequence | pending is zeroed with the new player (`shells.cpp:127`); add: `g_n`, `g_i` zeroed too | same place |

**One existing gap worth closing in the same change:** the gate request does not check that the gun in hand is still
the gun the shell went into (`shells.cpp:172-180`); `rack.cpp:143-145` does (it carries the gun's id into the request).
A swap in the one frame between the ask and the gate's run would put the round into the other gun. With two requests
per grab the window is hit twice as often. Carry the id and drop the request if it differs. `[inferred-static]`

### 2g. Files touched, smallest set

`shells.cpp` / `shells.h` (count, BETWEEN, port-relative poses, second shell asked of the pool, gun id in the request,
state file fields), `pool.cpp` / `pool.h` (which 2, COPIES), `handpose.cpp` (one spot name), new `shellrules.h` + its
test + a CMake entry, `tools/sim/shelltest.py`. NOT touched: `rack.cpp`, `gate.h`, `jointwriter.cpp`, `fingerwall.cpp`,
`ammo.*`. `shells.cpp` is 282 lines today, well under the size limit after this.

Nothing is copied from the old build. It was read for two facts only: one shell joint per gun, and its grab rule
"2, or fewer: no more than carried, no more than the gun has room for" (`dev-archive/native/src/shells.h:6`), which is
Tefa's own sentence. The old build's LT step is exactly what Tefa has now dropped.

---

## 3. A pure rule header: `src/shellrules.h` (sums only, no game calls)

In the style of `griprules.h`: the header is the shipped rule, `tests/shellruletest.cpp` plays every case, one
`add_executable(shellruletest EXCLUDE_FROM_ALL tests/shellruletest.cpp)` block like `CMakeLists.txt:139`.
Proposed text — not compiled by me. `[hypothesis]` until built.

```cpp
// shellrules.h -- rebuild 2 (RE8-296): HOW MANY SHELLS A POUCH GRAB TAKES, AND WHEN EACH GOES IN. No game in this file.
#pragma once

namespace vr8::shellrules {

constexpr int PER_GRAB = 2;

// how many shells one pouch grab takes. carried / loaded / cap as ammo.h gives them (-1 = not known);
// pending = rounds already asked of the game and not yet answered. Not known = the careful answer, one.
inline int grab_count(int carried, int loaded, int cap, int pending) {
    if (carried == 0) return 0;
    const int have = carried < 0 ? 1 : carried - pending;
    const int room = (cap <= 0 || loaded < 0) ? 1 : cap - loaded - pending;
    int n = PER_GRAB;
    if (have < n) n = have;
    if (room < n) n = room;
    return n < 0 ? 0 : n;
}

enum class Phase { SLIDE, BETWEEN, DONE };
struct At { Phase phase; int shell; float k; };   // shell: 0 the first, 1 the second; k: 0..1 through the phase

// where the sequence is, t seconds after the first shell reached the port, n shells in the hand
inline At at(float t, int n, float slide_s, float between_s) {
    if (n <= 0 || t < 0.0f || !(slide_s > 0.0f)) return {Phase::DONE, 0, 1.0f};
    const float period = slide_s + (between_s > 0.0f ? between_s : 0.0f);
    int i = (int)(t / period);
    if (i >= n) return {Phase::DONE, n - 1, 1.0f};
    const float r = t - (float)i * period;
    if (r < slide_s) return {Phase::SLIDE, i, r / slide_s};
    if (i == n - 1) return {Phase::DONE, i, 1.0f};
    return {Phase::BETWEEN, i, (r - slide_s) / (period - slide_s)};
}

// how many shells' slides have ended by t: the frame step asks the game for one round each time this goes up
inline int slid_in(float t, int n, float slide_s, float between_s) {
    int done = 0;
    const float period = slide_s + (between_s > 0.0f ? between_s : 0.0f);
    for (int i = 0; i < n; ++i) if (t >= (float)i * period + slide_s) ++done;
    return done;
}

// may the NEXT shell start its slide? (asked once, when BETWEEN begins)
inline bool next_may_start(bool same_gun, bool last_went_in, int carried, int loaded, int cap, int pending) {
    return same_gun && last_went_in && grab_count(carried, loaded, cap, pending) >= 1;
}

// does letting LG go end it? only before the port; from the port on the loading finishes by itself
inline bool lg_ends_it(bool at_port_or_past, bool lg_held) { return !at_port_or_past && !lg_held; }

} // namespace vr8::shellrules
```

**Test cases for `tests/shellruletest.cpp`** (each expected value written out by hand in the test, not by calling the
header twice):

Grab count
1. carried 10, loaded 0 of 4, pending 0 -> 2
2. carried 1, loaded 0 of 4 -> 1 (only one carried)
3. carried 10, loaded 3 of 4 -> 1 (room for one)
4. carried 10, loaded 4 of 4 -> 0 (full)
5. carried 0 -> 0
6. carried 10, loaded 2 of 4, pending 1 -> 1 (one already on its way)
7. carried 2, loaded 0 of 4, pending 1 -> 1; carried 1, pending 1 -> 0
8. carried -1 (not known) -> 1; cap -1 or loaded -1 with carried 10 -> 1
9. every carried 0..5 x loaded 0..cap x pending 0..2 for cap 4 and cap 8: the answer is never above 2, never above
   carried - pending, never above cap - loaded - pending, never below 0 (a sweep, the bound written out in the test)

Sequence, with slide 0.45 and between 0.25
10. n = 2: t 0 -> SLIDE shell 0 k 0; t 0.225 -> SLIDE shell 0 k 0.5; t 0.45 -> BETWEEN shell 0 k 0; t 0.575 -> BETWEEN
    k 0.5; t 0.70 -> SLIDE shell 1 k 0; t 1.149 -> SLIDE shell 1; t 1.15 -> DONE
11. n = 1: t 0.44 -> SLIDE shell 0; t 0.45 -> DONE (no BETWEEN after the last shell)
12. n = 0 or t < 0 or slide 0 -> DONE (no divide by zero)
13. between 0: n = 2 goes SLIDE, SLIDE, DONE with no BETWEEN
14. slid_in, n = 2: t 0.44 -> 0; 0.45 -> 1; 1.14 -> 1; 1.15 -> 2; 99 -> 2. n = 1: never above 1
15. slid_in never goes down as t goes up (a sweep in steps of 1/90 s: one step up at a time, so one request per frame at most)

Carrying on, and LG
16. next_may_start: same gun, last went in, carried 5, loaded 1 of 4 -> yes
17. another gun -> no; last did not go in -> no; carried 0 -> no; loaded 4 of 4 -> no
18. lg_ends_it: before the port, LG off -> yes; before the port, LG on -> no; at the port, LG off -> NO; at the port, LG on -> no

The pump rule, played against the count (rack.cpp's line written out again in the test, as gripruletest does)
19. loaded 0 -> 1 -> 2: "due" raised exactly once, at 0 -> 1
20. loaded 2 -> 3 -> 4: never raised
21. loaded 0 -> 2 in one step: raised once
22. pump already due from a shot (3 -> 2), then 2 -> 3 -> 4: stays due, no second raise

---

## 4. What `tools/sim/shelltest.py` must additionally measure

Today (`dev-archive/rebuild2/tools/sim/shelltest.py`): one grab, LG at the pouch, state must be 1 (`:46-47`), the robot
steers the shell to the port (`:53-63`), then it prints loaded / carried / taken / in before and after (`:43`, `:72`).
It prints and judges nothing: there is no pass or fail line. `[inferred-static]`

**The state file needs these added under "shells"** (`shells.cpp:273-280`) so the test can see them: `n` (shells in the
hand), `i` (which is going in), `phase` (0 none, 1 hand, 2 slide, 3 between), `grabs`, `shell2_w` (the second shell's
place, or null), `hand_w` (the left hand target while the part holds it), `t_in` (the mod's clock at each round's
request, the last two). `rack.pump` is already in the state (`rack.cpp:168`).

**New measurements, each a PASS / FAIL line:**

1. **Two from one grab:** after LG at the pouch `n` = 2 and `grabs` went up by 1.
2. **Both go in:** loaded +2 and carried -2 against the "before" numbers, `in` +2.
3. **One after the other:** the two `t_in` stamps are `SLIDE_S + BETWEEN_S` apart, within two frames; `phase` was seen
   in the order 1, 2, 3, 2, 0 (sample the state fast through the sequence; keep the list).
4. **No trigger:** the robot's LT and RT stay at 0 for the whole run; say so in the output.
5. **LG let go at the port:** as soon as `phase` first reads 2, set `lg=0`. Loaded must still end +2.
6. **Hand taken away mid-sequence:** as soon as `phase` reads 2, move the left controller 40 cm off. Loaded still +2,
   and `hand_w` stays within a few cm of `port_w` until `phase` is 0.
7. **Only one carried:** carried set to 1 -> `n` = 1, loaded +1, never `phase` 3.
8. **Room for one:** loaded = capacity - 1 -> `n` = 1, loaded +1.
9. **Full gun:** `n` stays 0, state stays 0.
10. **Empty gun, the pump:** loaded 0 before; `rack.pump` false before, true after the first round and still true after
    the second; the log has exactly ONE "the first round into an empty gun" line for this run.
11. **Let go before the port:** grab two, `lg=0` while `phase` is 1 -> loaded and carried unchanged, `n` = 0.
12. **The second shell is really there:** while `phase` is 1, `shell2_w` is not null and lies 1.5 to 3 cm from
    `shell_w`; pictures (the test's existing `gunview.shot`) at: two in hand, mid slide 1, mid BETWEEN, mid slide 2.
13. **Gun swap mid-sequence** (if the robot can change weapon): after the first `t_in`, swap. The shotgun ends +1, the
    other gun's count is unchanged, carried -1.
14. **A no-input control run** beside each (the standing rule on input tests): the same walk with LG never pressed must
    leave loaded and carried unchanged.

Cases 7 to 10 need the count set up first (a named save, or the rounds set through the tools the session already
has); the test should print which setup it found rather than assume.

---

## 5. What I could NOT establish from the files

1. **Whether a second copy of a shotgun draws correctly.** The code path for which 2 is the same as which 0, so it
   should; nobody has had two copies of one SHOTGUN at once (which 1 is magazine guns only). `[hypothesis]`
2. **The M1897's second shell.** Its copy shows mesh part 0, "the whole gun", hidden only by the Body joint being
   100 m away (`pool.cpp:433-436`). Two such copies is two more whole-gun meshes drawn far away. Cost and any visible
   side effect: unknown, needs a look and a frame-time read.
3. **Whether either gun's mesh has a second loose shell joint** (the W870's joint is named `..._FK_0`, which invites
   the question). If it had, one copy could carry both shells and the pool would need no change. I found no joint
   list for it in the files I read; the old build's note says one.
4. **The finger read while the hand is held at the port.** I designed around it on the strength of the comment in
   `gunrounds.h:29-31`; I did not measure how far off it would be.
5. **Every timing and the second shell's place in the hand** (0.25 s between, 2.1 cm beside): guesses. Whether the
   pull-back between the shells reads as "the hand pushing them in" is for Tefa's eyes.
6. **How fast the game's own count follows the request.** `rack.cpp` reads the count the frame after; if the count
   lags more than `BETWEEN_S` behind, `next_may_start` would judge on an old number. `g_pending` covers it by design,
   but it is unproven with two in a row.
7. **Whether the pool's making of the second copy finishes before the first grab** after a shotgun is first drawn
   (it queues behind the first copy and any spheres, one step a frame). Hence 2b's "take two, draw one" fallback.
8. **Whether the robot can set carried = 1 / loaded = capacity - 1 and change weapon** by itself: I was told not to
   run anything in `tools/sim`, and read only `shelltest.py` there.
9. **Whether RE8-292's wording still wants anything else for shells.** Its text says LT pushes them in; Tefa's line
   of 2026-12-26 on RE8-296 says no LT. I took the newer line as the rule for both rows.
10. **Nothing here is compiled or run.** The header in section 3 is a proposal as text.
