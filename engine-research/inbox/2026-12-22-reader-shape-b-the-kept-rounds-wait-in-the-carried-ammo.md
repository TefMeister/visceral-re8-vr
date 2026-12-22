# 2026-12-22 reader: RE8-223's save case as shape B, the exact change (the rounds for a rack wait in the carried ammo)

Written by the background reader of the 2026-12-22 live session. Read only: nothing run, built or deployed; no source
file changed. **A proposal, NOT applied.** Tefa's yes to shape B is in this session's prompt ("the kept rounds waiting in
the carried ammo across a save: yes"). The three shapes: `2026-12-22-reader-save-hook-for-the-kept-rounds.md`, section 4.2.
Source read: `dev-archive/rebuild2/native/src/` `rack.cpp`, `rack.h`, `ammo.cpp`, `ammo.h`, `reload.cpp`, `shells.cpp`,
`gunpick.cpp`, `plugin.cpp`. **Line numbers are of 2026-12-22 19:10; `reload.cpp` was being edited by the main session
while I read (its numbers moved by one between two of my reads): go by the function names.**
Tags: `[inferred-static]` read in code today; `[measured]` read in a log file today; `[reported]` a note says it (cited);
`[hypothesis]` my guess.

## 1. Today (b292 + b306), every place that touches the kept count

There are TWO things called `g_kept`. Only the first is this job; the second is named so nobody mixes them up.

| where | what | reads / writes |
| --- | --- | --- |
| `rack.cpp:20` `g_kept` (map gun id -> rounds) | the rounds waiting for a rack: REAL rounds held only in the plugin | the table below |
| `rack.cpp:27-32` `kept_now()` | the gun in hand's entry, or null | reads |
| `rack.cpp:35-46` `hold_back()` | `n = ammo::loaded()`; `g_kept[id] += n`; `ammo::set_loaded(0)`; display | WRITES (+n). Called from one place: `reload.cpp:279`, inside the seat's gate request, when the chamber was empty |
| `rack.cpp:48-56` `take_back()` | returns the entry and zeroes it | WRITES (0). Called from one place: `reload.cpp:260` `take_rounds_out()`, in the frame step (not in a gate request; it only moves a number) |
| `rack.cpp:58` `due()` | entry > 0 | reads. No caller outside `rack.cpp` today (searched `rack::due`) |
| `rack.cpp:105-108` the b306 step | on a new `ready::now().generation`: `g_kept.clear()`, `g_pump.clear()` | WRITES (all gone) |
| `rack.cpp:114` in `frame()` | no entry = nothing to watch | reads |
| `rack.cpp:124-137` the rack's gate request | `n = entry`; entry = 0; `ammo::set_loaded(n)`; `g_last_loaded = n`; display; `partmove::close_now()`; pulses | WRITES (0), gives the rounds to the gun |
| `rack.cpp:140-145` `state_json()` | `"rack":{"due":..,"kept":n,..}` | reads; goes out through `puppet.cpp:419` into `evp_state.json` |
| `tools/sim/rackround.py:84`, `boltproof.py:64`, `boltrightround.py:89` | read `rack.kept` from the state file | readers outside the plugin |
| `reload.cpp` (about line 47) `g_kept` (one int) | NOT the rack's: rounds of dropped magazines, "counted into the next fresh one" | its own writers: `seat_rounds` (265, 270), `drop_extra` (333), `new_gun` (345), and four places in the state machine (about 541, 569, 593, 638) |

How the rounds get into `rack.cpp`'s `g_kept` today (`reload.cpp:264-281` `seat_rounds`, inside ONE gate request)
`[inferred-static]`: `in` = the magazine's own rounds (the same magazine back in) or `reload.cpp`'s `g_kept` (a fresh one);
`ammo::set_loaded(chamber + in)`; for a fresh one `ammo::fill_from_carried()` (the game's `reload()`, takes the top-up
out of the carried ammo); then, chamber was 0: `rack::hold_back()` takes ALL of it back out. So a kept number is made of
two kinds of round: **T** = taken from the carried ammo a moment ago, and **P** = rounds that were already held only in the
plugin before the seat (a magazine's own, or dropped magazines').

## 2. Shape B in one paragraph

The gun stays empty for the game, as now. But the rounds are not held by the plugin: **T is never taken** (the game's
`reload()` is simply not called at the seat), and **P is put onto the carried ammo**. The plugin keeps only a NUMBER per
gun ("its seated magazine gets n at the rack"). At the rack `ammo::load_from_carried(n)` (the game's `reload(int)`) moves
them carried -> gun. The game's record is whole at every instant, so a save and a load are right by themselves. A number
can never make rounds: the worst a wrong number does is move fewer rounds than hoped.

## 3. The change, function by function

### 3.1 `ammo.h` / `ammo.cpp`: one new call

```cpp
// ammo.h, after line 21
int give_to_carried(int n);     // 2026-12-22 (RE8-223, shape B): n rounds of the gun in hand's kind ONTO the carried ammo.
                                // Returns how many the carried count really went up by (0 = none; the caller keeps the rest).
```

`ammo.cpp`, after `load_from_carried` (line 100). The route is the one `gunpick.cpp:100-131` `give_ammo_box()` already
uses and that worked today: `app.InventoryManager.createItemCore(System.UInt32, System.Int32, System.UInt32,
System.Int32)(bullet id, n, 0, 0)` -> `get_work()` -> (`set_stackSize(n)` when the made item says less) ->
`inventory.addItem(app.ItemCore.InstanceWork, System.Boolean, System.Boolean, System.Boolean)(work, false, false, false)`.
Shape:

```cpp
int give_to_carried(int n) {
    if (n <= 0) return 0;
    const int before = carried();
    const uint32_t id = bullet_item();
    if (before < 0 || id == 0) return 0;
    // ... createItemCore(id, n, 0, 0) -> get_work -> set_stackSize(n) if short -> inventory()->addItem(work, false, false, false)
    //     (move gunpick.cpp's making lines into one shared helper rather than typing them twice)
    const int after = carried();
    const int went = after >= 0 ? std::max(0, after - before) : 0;
    LOGI("%s ammo: %d round(s) given to the carried ammo: carried %d -> %d%s", TAG, n, before, after, went == n ? "" : " (NOT ALL COUNTED)");
    return went;
}
```

- `[measured]` today's game log, two lines of `gunpick`: "LEMI: an ammo box given (item 1179972000, 20 rounds asked, the
  box says 20; the case now holds 30, had 10)" and "F2: an ammo box given (item 3919597625, 8 rounds asked ...; the case
  now holds 8, had 0)". So rounds added this way ARE seen by `getTotalStackSize(id, false, false)`, with a stack there
  already (10 -> 30) and with none (0 -> 8). n=2.
- `[reported]` the opposite was written on 2026-11-25 for the GM 79 (dossier line 307, n=1): "a round given back by
  `addItem` goes to a hidden stack the carried count ignores". The two do not agree; the difference is not known (the
  GM 79's rounds, or how that item was made). That is why the function measures `carried()` before and after and
  returns the real difference, and why the caller has a fallback. b178's other way, for the record
  (`dev-archive/native/src/player.cpp:283-304` `give_back`): add n straight to the `StackSize` field of the first
  visible stack; it fails when there is no stack and can overfill one.
- Must be called inside a gate request (rule of `ammo.h:10`); the one caller below is.

### 3.2 `rack.h` / `rack.cpp`

`rack.h`: the header text (lines 8-16) rewritten to shape B; line 16 "KNOWN GAP" becomes what is left of it (3.5).
Lines 36-40 become:

```cpp
bool wanted();                       // the gun in hand takes a rack when it gets a magazine while empty (today's test inside hold_back)
// ONLY inside a request-gate ask, the gun in hand EMPTY: its seated magazine holds `own` rounds that were the plugin's
// (they go onto the carried ammo) and gets `top_up` more from the carried ammo at the rack. Nothing is put in the gun.
void owe(int own, int top_up);
// the magazine leaves before the rack. Returns the rounds that were held here (b292's way, the fallback) and sets
// *from_carried to the rounds its number stood for, cut down to what is carried now. The caller takes those out of
// the carried ammo inside its own gate request.
int take_back(int* from_carried);
```

`rack.cpp`:

```cpp
// line 20, one map becomes two
std::map<std::string, int> g_owed;   // per gun id: what its seated magazine gets at the rack. A NUMBER: the rounds are in the carried ammo
std::map<std::string, int> g_kept;   // per gun id: rounds the carried ammo would NOT take (give_to_carried came back short): held here, b292's way

// kept_now() (27-32) -> a number, not a pointer
int waiting_now() {                  // owed + held for the gun in hand; 0 = no rack due
    const gun::Now& g = gun::now();
    if (g.transform == nullptr || g.kind == nullptr) return 0;
    auto o = g_owed.find(g.kind->id); auto k = g_kept.find(g.kind->id);
    return (o != g_owed.end() ? o->second : 0) + (k != g_kept.end() ? k->second : 0);
}

// hold_back() (35-46) is replaced by these two
bool wanted() {
    const gun::Now& g = gun::now();
    return !switches::off("rack") && !switches::off("partmove") && g.kind != nullptr && g.kind->rack && g.slide != nullptr;
}
void owe(int own, int top_up) {
    const gun::Now& g = gun::now();
    if (g.kind == nullptr) return;
    const int given = ammo::give_to_carried(own);                 // 0 when own is 0: the usual case
    if (given < own) g_kept[g.kind->id] += own - given;            // not taken (no room, or not counted): held here as before
    g_owed[g.kind->id] = given + std::max(0, top_up);
    ammo::tell_display();
    g_worked = false;
    LOGI("%s rack: the %s was empty: its magazine's %d round(s) wait in the carried ammo until it is racked (%d given back to it, %d held here; the game still sees the gun empty)",
         TAG, g.kind->name, given + std::max(0, top_up), given, own - given);
}

// take_back() (48-56)
int take_back(int* from_carried) {
    *from_carried = 0;
    const gun::Now& g = gun::now();
    if (g.kind == nullptr || waiting_now() == 0) return 0;
    const int owed = g_owed[g.kind->id], held = g_kept[g.kind->id];
    g_owed.erase(g.kind->id); g_kept.erase(g.kind->id);
    *from_carried = std::min(owed, std::max(0, ammo::carried()));   // a reader: allowed in the frame step
    g_worked = false;
    LOGI("%s rack: the magazine leaves before the rack: %d round(s) go with it (%d out of the carried ammo of %d owed, %d held here)",
         TAG, *from_carried + held, *from_carried, owed, held);
    return held;
}

bool due() { return waiting_now() > 0; }                             // line 58
```

`frame()`:

```cpp
// the b306 step (105-108) under shape B
if (const unsigned gen = ready::now().generation; gen != player_gen) {
    int held = 0; for (const auto& k : g_kept) held += k.second;
    if (player_gen != ~0u && (!g_owed.empty() || held > 0 || !g_pump.empty()))
        LOGI("%s rack: a new player (a load): %d rack(s) due are forgotten (their rounds are in that player's carried ammo), %d round(s) held here are let go, the due pumps too",
             TAG, (int)g_owed.size(), held);
    player_gen = gen; g_owed.clear(); g_kept.clear(); g_pump.clear(); g_last_loaded = -1; g_pump_back = false;
}
...
// NEW, after pump_frame() (line 113): a number is only good while the gun is empty. Something else loaded it
// (the game's own reload, the shop, a cutscene's refill): forget the number. Costs no rounds: they were never ours.
if (g.kind != nullptr && ammo::loaded() > 0) {
    auto o = g_owed.find(id);
    if (o != g_owed.end()) { LOGI("%s rack: the %s has %d round(s) in it by another way: its rack is no longer due (%d stay in the carried ammo)", TAG, g.kind->name, ammo::loaded(), o->second); g_owed.erase(o); }
}
if (waiting_now() == 0) { g_worked = false; return; }                // was: kept_now() == nullptr (line 114)

// the rack's gate request (124-137)
gate::ask(gate::Kind::Reload, [gun_id]() {
    const gun::Now& now = gun::now();
    if (now.kind == nullptr || gun_id != now.kind->id) return;
    auto o = g_owed.find(gun_id); auto k = g_kept.find(gun_id);
    const int owed = o != g_owed.end() ? o->second : 0, held = k != g_kept.end() ? k->second : 0;
    if (owed + held <= 0) return;
    g_owed.erase(gun_id); g_kept.erase(gun_id);
    if (held > 0) ammo::set_loaded(held);                              // the held ones first, as b292 did
    const int got = owed > 0 ? ammo::load_from_carried(owed) : 0;      // the game's reload(n): carried -> gun
    const int in = std::max(0, ammo::loaded());
    g_last_loaded = in;      // a bolt gun: these rounds are the rack's own, not "the first one in"
    ammo::tell_display();
    if (in > 0) { partmove::close_now(); bridge::pulse(0, 0.8f); bridge::pulse(1, 0.8f); }
    LOGI("%s rack: the %s is RACKED: %d round(s) in (%d of %d from the carried ammo, %d held here)%s", TAG, now.kind->name, in, got, owed, held,
         got < owed ? "; the carried ammo no longer had them all (used by another gun, sold or dropped since)" : "");
});
```

`state_json()` (140-145): `"kept"` = `waiting_now()` (the three robot scripts keep working), plus `"held":<g_kept part>`
so a test can tell the two apart.

### 3.3 `reload.cpp`

```cpp
// take_rounds_out() (257-262)
void take_rounds_out() {
    const int loaded = std::max(0, ammo::loaded());
    const int chamber = loaded > 0 ? 1 : 0;
    int from_carried = 0;
    const int held = rack::take_back(&from_carried);                   // its own statement: from_carried is set by the call
    g_mag_rounds = loaded - chamber + held + from_carried;
    gate::ask(gate::Kind::Reload, [chamber, from_carried]() {
        if (from_carried > 0) {                                        // shape B: the owed rounds leave the carried ammo WITH their magazine:
            const int got = ammo::load_from_carried(from_carried);     // into the (empty) gun ...
            if (got != from_carried) LOGW("%s reload: the magazine was counted with %d round(s) from the carried ammo but only %d were there", TAG, from_carried, got);
        }
        ammo::set_loaded(chamber);                                     // ... and out again in the same request: the game never sees a loaded gun
        ammo::tell_display();
    });
    say(...as today...);
}

// seat_rounds() (264-281): the part inside the gate request
        const int chamber = std::max(0, ammo::loaded());
        const int cap = ammo::capacity();
        int in = give;
        if (cap > 0 && chamber + in > cap) { g_kept += chamber + in - cap; in = cap - chamber; }
        if (chamber == 0 && rack::wanted()) {                          // NEW: shape B. Nothing goes into the gun, nothing leaves the carried ammo
            const int carried = std::max(0, ammo::carried());          // read BEFORE owe() adds `in` to it
            const int top_up = fresh && cap > 0 ? std::min(std::max(0, cap - std::max(0, in)), carried) : 0;   // what fill_from_carried() would have taken
            rack::owe(std::max(0, in), top_up);
            bridge::pulse(1, 0.7f);
            LOGI("%s reload: a %s magazine is in an EMPTY gun: %d round(s) wait for the rack (%d of its own or kept, %d from the carried; capacity %d)", TAG,
                 fresh ? "fresh" : "kept", std::max(0, in) + top_up, std::max(0, in), top_up, cap);
            return;
        }
        ... the rest as today, WITHOUT line 279 (`if (chamber == 0) rack::hold_back();`): with rack::wanted() false there is no rack
```

Everything else in `reload.cpp` stays: once a magazine is out of the gun its rounds are the plugin's, as now.

### 3.4 What the b306 step becomes

It stays, and it gets harmless. Under b292 it had to choose between two wrongs: keep the rounds across a load (free
rounds) or drop them on every new player object (and nobody has measured whether `generation` also goes up outside a
load: there the rounds are simply GONE). Under shape B the step forgets NUMBERS; the rounds are in the carried ammo of
whichever player is there. A load of an older save: that save's own counts, nothing added. A player change that is not
a load: the gun is empty and wants a fresh magazine and a rack, the rounds are still carried. Only the fallback part
(`g_kept`, rounds the carried ammo refused) is still real rounds let go.
Robot proof as the prompt asks: rack due, load the church save -> the log says "a new player (a load)"; the gun holds
what the save says; the carried count is the save's.

### 3.5 What is still open after shape B (said so nobody thinks it is closed)

- A save made while a magazine is OUT of the gun (in the hand, falling, in the palm) still loses that magazine's
  rounds: `g_mag_rounds`, `g_extra_rounds` and `reload.cpp`'s `g_kept` are plugin-held, as they always were. Seconds,
  not minutes, but an autosave can land there `[inferred-static]`.
- **A fault of b306's family, not on the board `[inferred-static]`:** `reload.cpp:457` on a new player only forgets the
  left hand. `reload.cpp`'s `g_kept` (dropped magazines' rounds), `g_mag_rounds`, `g_extra_rounds` and `g_left_out` live
  through a load, and `new_gun()` (341-347) even adds a magazine that was out to `g_kept`. Drop a magazine with 7 in
  it, load an older save: the next fresh magazine takes 7 fewer from the carried ammo. Fix in the same build: on the
  new generation, zero those four with one log line. (With `give_to_carried` in hand, a dropped magazine's rounds
  could go straight to the carried ammo too and that pool would disappear: a later step, Tefa's rules about dropped
  magazines first.)
- After loading a save that was MADE while a rack was due: the gun is empty, slide back, no rack owed. The player
  takes a fresh magazine and racks. No rounds lost, one extra reload. Worth one line to Tefa.

## 4. The cases that could count rounds twice or lose them

| case | under shape B | verdict |
| --- | --- | --- |
| **Gun swapped while a rack is due** | the number stays per gun id; the rounds are ordinary carried ammo meanwhile | nothing lost or made. NEW behaviour: another gun of the same ammo can use them (the three handguns share handgun ammo; the SYG-12 shares shells with the M1897 / W870, whose `shells.cpp:166` takes from the same carried stack one by one). Back on the first gun the rack gives `min(owed, carried)`; the log line says so. Under b292 they were reserved |
| Two guns both owed from the same ammo | each number claims from one stack; the first rack gets its fill, the second what is left | nothing made: `reload(n)` cannot give more than is carried `[hypothesis for n > 1, see 5]` |
| Magazine pulled before the rack, after the carried ammo shrank | `take_back` cuts the number to `carried()` before `g_mag_rounds` is set | THE double-count spot: without that `min`, the magazine in the hand would hold rounds that are no longer anywhere. One frame lies between the read (frame step, `plugin.cpp:126`) and the take (`gate::run`, `plugin.cpp:116`, next frame); nothing of ours takes magazine-gun ammo in that frame; the LOGW catches it if it ever happens |
| Pulled before the rack, the same magazine back in | out: carried -> magazine (`from_carried`); in again with chamber 0: `owe(own = n, 0)` gives them back to the carried ammo | a round trip through `give_to_carried`: the one path where that call is used in everyday play. Net zero when it works |
| **Carried stack / case full** | the usual path (fresh magazine, nothing dropped before) ADDS nothing to the carried ammo: no room is needed. Only `own > 0` adds | when `addItem` refuses or the count does not go up, the remainder is held in `g_kept` as b292 did: not lost, but the save gap is back for those rounds only. Whether an added stack merges into the one there or takes a new place in the case is not known `[hypothesis]` |
| `give_to_carried` adds to a hidden stack (the 2026-11-25 report) | `carried()` does not go up -> treated as not given -> held in `g_kept` AND the hidden item exists | rounds counted twice on paper, but the hidden ones cannot be loaded (`getTotalStackSize` does not see them); harmless clutter, said by the "NOT ALL COUNTED" log line. Today's log says it does not happen for LEMI / F2 ammo |
| **The stack's item gone at zero** (carried 0 when the rack comes: another gun shot them all) | `load_from_carried` gives 0, the gun stays empty, the number is dropped, no slide close, the log says why | nothing lost: they were used. And `give_to_carried` with no stack there: today's F2 line (0 -> 8) says a new stack is made `[measured, n=1]` |
| Seat with nothing carried and nothing of its own | `owe(0, 0)`: no number, no rack due, an empty magazine in an empty gun | as b292 (`hold_back` returned false at n = 0) |
| **Shells guns** (M1897, W870) and the F2's bolt after a shot | untouched: `g_pump` keeps no rounds (`rack.h:17-20`), `hold_back` was never called for them (only `seat_rounds` calls it, and they have no magazine seat) | no change. The SYG-12 (magazine + charging handle) and the F2's magazine go through `seat_rounds` like a pistol |
| The game's own reload fills the gun while a number is owed | the new "loaded > 0" check in `frame()` forgets the number | under b292 the rack's `set_loaded(n)` would then have overwritten whatever the game had put in (those rounds lost). Under B: nothing |
| A load / a death / a new scene | numbers forgotten (3.4) | nothing made, nothing lost |
| Rack asked, gun changed before the gate runs it | the request returns without touching the numbers (the `gun_id` check, as today) | still due on that gun |
| Capacity changes while owed (the shop, the LEMI's long magazine) | `reload(n)` is the game's own: it will not overfill `[hypothesis]`; what does not fit stays carried | nothing lost |

## 5. What must be seen on the robot before this is believed

1. `[hypothesis]` **`reload(System.Int32)` with n > 1 on a magazine gun** moves exactly n (it is proven for n = 1 on the
   shotguns, `shells.cpp`; b178 called it with other n on the GM 79). The existing log line prints it: "ammo: the game's
   reload(10): loaded 0 -> 10, carried now 20". `rackround.py` on the LEMI shows it in one run.
2. `[hypothesis]` **`reload(n)` then `set_loaded(0)` inside one request does not let the slide go or play anything**
   (`take_rounds_out`, magazine pulled before the rack). b292's seat does `reload()` then `set_loaded(0)` in one request
   and the slide stays back (rackround PASS, notes 2026-12-22c-e `[reported]`), so it is likely.
3. `give_to_carried` on a same-magazine re-seat: carried before and after in the log; and where the rounds show in the
   case (one stack or two).
4. The carried counter on the hand / HUD while a rack is due shows the waiting rounds (the cost Tefa accepted).
5. The load case (3.4), and one save MADE while due then loaded: gun 0, carried whole.
6. `rackround.py` expects "rounds kept > 0, the gun's own count still 0" after the seat and "the gun's count = the kept
   rounds" after the rack: both still true (`kept` = the number). New to assert: carried does NOT go down at the seat
   and goes down by `kept` at the rack.

Build order suggested `[hypothesis]`: one build for 3.1-3.3 with the usual path only exercised first (`own` = 0: no
`give_to_carried` call at all, so points 1, 4, 5, 6); then the re-seat and dropped-magazine paths (points 2, 3).
