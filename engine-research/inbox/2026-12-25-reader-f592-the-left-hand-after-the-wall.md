# 2026-12-25 reader: F-592 / RE8-268, "one push in ten of the hand wall does not reach the left hand"

Written by the background reader of the 2026-12-25 live session. Read only: no game run, nothing under `dev-archive/` changed.
Read: the wall's own record of the run in question (`walkrec/wall-20261225-005748.csv`), that run's log, the sources at `632ce2e`,
and the loader's own source at the installed commit (`praydog/REFramework` `22c713ce`, `src/mods/vr/games/RE8VR.cpp`).
Tags: `[measured]` = counted by me today in that record / log; `[inferred-static]` = read in code; `[hypothesis]` = my guess.

## 0. The answer

**Nothing overwrites the left hand after the wall. No ask of the wall was refused in those 196 pictures.** They are two stretches with
two causes, and in both the wall read the hand in the wrong place BEFORE it pushed:

| Stretch (time in the record) | Pictures | Cause | Whose mistake |
| --- | --- | --- | --- |
| B: 430.95 to 433.05 s, SYG-12, after a rack check | 101 | the arm is past its reach; the rubber arm (`armstretch.cpp`) is written after the wall read the joints | the counter's, AND the wall's sums |
| A: 234.98 to 237.02 s, M1897 | 95 | the GAME'S OWN shotgun reload is playing; the loader aims the left hand at a place by the feet, out of reach | a real fault, ours (`nodock.cpp`) |

The right hand reads 0 of 1919 because its arm was never past its reach during a push, and no code places it on a reload motion.

## 1. The count, reproduced `[measured]`

Pushes above 0.2 cm before t = 520 s: left **1944**, right **1919**: the board's two numbers exactly. Of the left ones the record's
`ride_l_cm` is above 0.2 cm in 197 (above 0.25 cm: 195): 95 in A, 101 in B, one lone 0.23 cm picture. Nothing outside A and B.

`ride` (`wall.cpp` `after_flush`) = the drawn wrist against `g_expect` = the wrist JOINT as read in `wall::pose()` + the push. It does not ask
whether the hand got to the target the wall asked for. Anything that moves the drawn hand between that read and the draw counts as a miss.

## 2. "First ask wins" is not it `[disproved]` for the 196

- `jointwriter::flush()` counts every refused hand ask. The log's minute lines over A (00:57:30 to 00:58:30) and over B (01:01:30 to
  01:02:30) both say **0 refused** `[measured]`.
- The counter itself works: later in the same run (t = 681.52 to 681.71 s, LEMI, a spare just gone in) `reload.cpp` holds the hand under the new
  magazine for a moment (`g_dwell_until`, state SEATED, so the wall's `mag_seated()` test does not stand it down). 11 pushed pictures there ride
  12 cm, and that minute's line says **11 refused** `[measured]`. So a refused ask is real but was 11 pictures of the whole run, after the
  board's count was taken. While it lasts the wall still pushes the GUN hand (1.2 to 1.3 cm) away from a left hand that is not there.
- Not the cause either: `kick.cpp` (right hand only), `approach.cpp` (moves the target, not the joint, so it WOULD show as a miss; the only keys in
  `tracks.json` are the LEMI's `near-part`, all zero), `carry_gun_now` (0 pictures here), `bodyposer.cpp` (`body.json` empty: no bone length asked),
  `re8_vr.lua` (its last solve is PrepareRendering PRE, before all of ours) `[inferred-static]`.

## 3. Stretch B: the rubber arm `[measured]`

Order in `plugin.cpp`: `wall::pose()` reads the joints -> ... -> `armstretch::pose()` -> `flush()`. Past the arm's reach the joints stand at 0.549 m from the
shoulder while the hand is drawn at up to 1.8 times that. The dossier says it already ("the arm joints are read UNSTRETCHED", 2026-12-23,
F-537); `shells.cpp` got `armstretch::shift()` for it, `wall.cpp` did not.

Proof by numbers: the log's `armstretch: ... target is D m from the shoulder, the arm L m: xK (now xk)` lines give the stretch in cm; the record gives
the miss in the same picture (clocks matched on 9 of 9 docks):

| t (s) | stretch from the log | miss in the record |
| --- | --- | --- |
| 425.45 | 3.84 cm | 4.08 cm |
| 430.45 | 6.59 cm | 6.71 cm |
| 479.79 | 32.39 cm | 32.35 cm |
| 686.75 | 9.88 cm | 9.76 cm |

47 settled samples from 3.8 to 32.4 cm: mean difference 0.09 cm, the worst 0.46 cm. In B the miss runs on from that 6.71 cm without a break
(at most 0.24 cm of change from picture to picture while pushing), 9.6 to 11.1 cm.

**What it means in play:** past the arm's reach the wall judges a left hand and forearm up to 32 cm short of the drawn ones. In B it pushed the
gun hand by up to 0.6 cm for a forearm drawn somewhere else; the other way round, a stretched hand can pass through the right arm unpushed
`[hypothesis: the record has no positions, so how often is not known]`. The small 0.1 to 0.4 cm flicker with the LEMI around t = 800 to 816 s is the
same thing at the edge of the reach (stretch x1.00 to x1.01 easing in and out) `[measured: the log's stretch lines at those moments]`.

## 4. Stretch A: the arm points at the feet while the game reloads a shotgun

The chain, each link checked:

1. The robot's check fills the M1897 by "the game's own dry-pull reload" (`caseround.py`). Upper body motions 2514, 2511, 2512 at 00:58:24.6 to 26.4; A ends
   in the same picture in which motion 2513 begins (00:58:27.77) `[measured]`.
2. While the game reloads (`app.PlayerStatus.get_isReload`), the loader does not use the left controller: it sets `lh_pos = lh_grip_position`, the place the
   ANIMATION's left wrist has against the gun hand (`RE8VR.cpp` line 383) `[inferred-static]`.
3. It finds that wrist with `getJointIndexByNameHash`, and our `nodock.cpp` answers that question with joint 0, the root at the feet, whenever a gun is in
   hand. Meant to keep his two-hand dock out of reach; during a reload it becomes the TARGET `[inferred-static]`.
4. The log at the first moment: "the left hand's target is **1.578 m** from the shoulder, the arm 0.549 m" with the controller resting at the pouch
   `[measured]`. In A there is no 44 cm stretch in the miss, so the target was further than 3 arm lengths (1.65 m), where `armstretch` ignores it
   (`FAR_IGNORE`) `[inferred-static from measured]`.
5. A hand at the end of a straight arm toward a target out of reach hardly moves when that target is moved by 1 or 2 cm: the miss is 0.885 to 0.933 of the
   push in all 95 pictures `[measured]`. That is why the push "did not arrive".

**What it means in play:** each time a shotgun reloads by itself (empty trigger pull, or a tap of B, RE8-246 T1), the left arm swings away from the
controller and points down for about 3 s, and the wall pushes the gun hand up to 1.95 cm out of its way `[measured: push_r; what it LOOKS like nobody
has reported]`. Magazine guns are not touched: their own reload is skipped.

## 5. What settles it in the running game

No build needed, one probe while the M1897 reloads by itself (empty, right trigger, left hand held out to the side):

```lua
-- every picture: is the game reloading, and how far is the left hand's target from the hand as drawn
re.on_application_entry("PrepareRendering", function()
    if not re8vr.is_reloading or re8vr.left_hand_ik == nil then return end
    local t = re8vr.left_hand_ik:get_field("Target"):call("get_Position")
    local h = re8vr.transform:call("getJointByName", "L_Hand"):call("get_Position")
    log.info(string.format("[f592] reload: target %.2f %.2f %.2f, hand %.2f %.2f %.2f, apart %.2f m", t.x, t.y, t.z, h.x, h.y, h.z, (t - h):length()))
end)
```

- **More than 1 m apart, the target near the floor:** section 4 is right. - **A few cm apart:** it is wrong, and A needs another look.
- With the patch in, the new line `wall: did the pushes arrive: left N asked, N placed by another part, N fell short` answers the board row by itself:
  expected in the same robot round of 14 passes: almost none fell short (a handful while the stretch eases in or out over about 8 pictures).
- One picture of the M1897 mid-reload shows the arm.

## 6. The patch (not applied; `[compile-verified]` on copies with the project's own flags, /W4, no warning; never run)

What it does: (1) the wall adds `armstretch::shift()` to both ends of each forearm before its sums (exact: every joint from the elbow down is scaled about
the shoulder by one factor); (2) it stands down as `held` when a part above it already asked for a hand, and as `reload` during the game's own reload;
(3) `nodock` lets go during the game's own reload, so the left hand follows the reload motion on the gun, as the loader ships it; (4) the counter asks the IK
target itself: elsewhere = another part's hand, there but the hand 5 mm off = a real miss. `git apply --check` is clean on `c8d384e`.

**A choice for Tefa inside (3):** left hand on the game's reload motion (this patch, the stock look), or left hand stays on the controller. The second needs no
`nodock` change: in our `update_hand_ik()` in `re8_vr.lua`, one line before `re8vr:update_hand_ik()`: `re8vr.is_reloading = false` while a gun is in hand (the
loader's field is only read by that solve, refreshed each frame by `utility/RE8.lua`; the script writes `is_in_cutscene` the same way)
`[inferred-static, not tried]`.

The loader reads its flag at UpdateBehavior pre, the same moment `nodock::frame()` runs, so the two should change in the same picture `[inferred-static]`.

```diff
diff --git a/dev-archive/rebuild2/native/src/gun.cpp b/dev-archive/rebuild2/native/src/gun.cpp
index 4349f47..a607056 100644
--- a/dev-archive/rebuild2/native/src/gun.cpp
+++ b/dev-archive/rebuild2/native/src/gun.cpp
@@ -141,6 +141,21 @@ void refresh() {
 
 const Now& now() { return g_now; }
 
+bool game_reloads() {
+    const auto& player = ready::now();
+    if (player.player == nullptr) return false;
+    static MO* updater = nullptr;
+    static unsigned generation = ~0u;
+    if (generation != player.generation || !is_managed(updater)) {
+        generation = player.generation;
+        updater = nullptr;
+        for (const char* type : {"app.PlayerUpdater", "app.PlayerUpdaterFPS", "app.PlayerUpdaterPl2001", "app.PlayerUpdaterPl2001FPS"})
+            if (updater == nullptr) updater = component(player.player, type);
+    }
+    bool on = false;
+    return updater != nullptr && dyn_value(dyn_ptr(updater, "get_playerstatus"), "get_isReload", &on, sizeof on) && on;
+}
+
 bool is(const char* kind_id) { return g_now.kind != nullptr && std::strcmp(g_now.kind->id, kind_id) == 0; }
 
 } // namespace vr8::gun
diff --git a/dev-archive/rebuild2/native/src/gun.h b/dev-archive/rebuild2/native/src/gun.h
index b89694f..1682a97 100644
--- a/dev-archive/rebuild2/native/src/gun.h
+++ b/dev-archive/rebuild2/native/src/gun.h
@@ -49,5 +49,8 @@ inline const wchar_t* const SHELL_JOINTS[] = {L"Bullet", L"ShotgunCartridge_FK_0
 void refresh();          // UpdateBehavior pre, after ready::refresh()
 const Now& now();
 bool is(const char* kind_id);   // the gun in hand is this one ("ri3046_Inventory")
+// F-592: the game's OWN reload is playing: the loader's own test (RE8VR.cpp: the player updater's status, get_isReload). While it
+// is, the loader puts the left hand on the reload motion instead of on its controller
+bool game_reloads();
 
 } // namespace vr8::gun
diff --git a/dev-archive/rebuild2/native/src/nodock.cpp b/dev-archive/rebuild2/native/src/nodock.cpp
index 44ec43b..620a2d1 100644
--- a/dev-archive/rebuild2/native/src/nodock.cpp
+++ b/dev-archive/rebuild2/native/src/nodock.cpp
@@ -63,7 +63,9 @@ void frame() {
         if (void* p = field_data(ik, "<HashJoint2>k__BackingField"); p != nullptr) hash = *(uint32_t*)p;
     }
     g_hash.store(hash, std::memory_order_relaxed);
-    const bool on = g_hooked && hash != 0 && gun::now().transform != nullptr && ready::now().hands_are_players;
+    // F-592: not while the game's own reload plays (a shotgun's, on a tap of B): the loader then puts the left hand where the
+    // reload motion has it against the gun, and with joint 0 answered that place is the feet: the arm pointed there for 3.2 s
+    const bool on = g_hooked && hash != 0 && gun::now().transform != nullptr && ready::now().hands_are_players && !gun::game_reloads();
     g_on.store(on, std::memory_order_relaxed);
     if (on != g_was_on) {
         g_was_on = on;
diff --git a/dev-archive/rebuild2/native/src/wall.cpp b/dev-archive/rebuild2/native/src/wall.cpp
index 6f368ec..3cc724e 100644
--- a/dev-archive/rebuild2/native/src/wall.cpp
+++ b/dev-archive/rebuild2/native/src/wall.cpp
@@ -4,6 +4,7 @@
 #include "solids.h"
 #include "switches.h"
 
+#include "armstretch.h"
 #include "base.h"
 #include "bridge.h"
 #include "gun.h"
@@ -38,6 +39,8 @@ constexpr int RECORD_MAX = 200000;         // lines per run
 constexpr float MIN_PUSH_M = 0.0005f;      // less than half a millimetre is not asked for
 constexpr float MAX_PUSH_M = 0.20f;        // more than this is a reading gone wrong: not asked for
 constexpr float REPORT_EVERY_S = 30.0f;
+constexpr float SAME_PLACE_M = 0.001f;     // F-592: the target within this of what was asked = our ask was the one written
+constexpr float MISS_M = 0.005f;           // ... and a hand further than this from it fell short
 constexpr int ARM_BALLS = 3;               // spheres along a forearm in the test mode (plus the hand's)
 
 const wchar_t* const HAND_NAMES[2] = {L"L_Hand", L"R_Hand"};
@@ -58,6 +61,9 @@ bool g_have = false, g_pushing = false;
 wallmath::Arm g_arms[2]{};
 wallmath::Out g_out{};
 Vec3 g_expect[2]{};
+Vec3 g_asked[2]{};                 // F-592: where this file asked each hand's IK target to be
+bool g_ask[2]{};                   // ... and whether it asked at all this picture
+int g_taken[2]{}, g_missed[2]{}, g_asks[2]{};   // since the last report: asks another part's ask won over / that fell short / all
 const char* g_stand_down = "";
 
 FILE* g_file = nullptr;
@@ -139,6 +145,7 @@ void draw(const wallmath::Arm arms[2], const Vec3 push[2]) {
 void pose() {
     g_have = false;
     g_pushing = false;
+    g_ask[0] = g_ask[1] = false;
     const auto& player = ready::now();
     const float now = now_s();
     read_file(now);
@@ -156,6 +163,13 @@ void pose() {
     for (int i = 0; i < 2; ++i)
         if (g_hand[i] == nullptr || g_elbow[i] == nullptr || !joint_position().value(g_hand[i], &wrist[i], sizeof(Vec3)) ||
             !joint_position().value(g_elbow[i], &elbow[i], sizeof(Vec3)) || !finite(wrist[i]) || !finite(elbow[i])) return;
+    // F-592: the joints are read BEFORE the rubber arm is written (armstretch.cpp runs after this file), so past the arm's reach
+    // the wall judged a hand up to 32 cm short of the one drawn. Both ends of the forearm go where the stretch will draw them
+    for (int i = 0; i < 2; ++i) {
+        const Vec3 hand_out = armstretch::shift(i == 0, wrist[i]), elbow_out = armstretch::shift(i == 0, elbow[i]);
+        wrist[i] = wrist[i] + hand_out;
+        elbow[i] = elbow[i] + elbow_out;
+    }
     for (int i = 0; i < 2; ++i) g_arms[i] = {v(elbow[i]), v(wrist[i]), g_speed[i]};
     const bool gun_out = gun::now().transform != nullptr;
     const wallmath::Sizes sizes{g_hand_m, g_arm_m, g_palm_m, !gun_out};
@@ -164,10 +178,15 @@ void pose() {
 
     // when it stands down (it still measures)
     g_stand_down = "";
+    leftgrip::find_hand_iks();
+    Vec3 unused{};
+    const bool held[2] = {jointwriter::asked_hand_target(leftgrip::ik_left(), unused), jointwriter::asked_hand_target(leftgrip::ik_right(), unused)};
     if (!g_on) g_stand_down = "off";
     else if (bridge::flag(bridge::S_LEFT_ASLEEP) || bridge::flag(bridge::S_RIGHT_ASLEEP)) g_stand_down = "asleep";
     else if (leftgrip::docked() != leftgrip::Part::NONE) g_stand_down = "docked";
     else if (!reload::mag_seated()) g_stand_down = "magazine";
+    else if (held[0] || held[1]) g_stand_down = "held";      // F-592: a part above this one has placed a hand: our ask would be refused
+    else if (gun::game_reloads()) g_stand_down = "reload";   // F-592: the left hand is on the game's reload motion, not on its controller
     else if (puppet::on()) g_stand_down = "puppet";   // 2026-12-05: the app places the left hand (puppet.h)
     Vec3 push[2] = {v(g_out.push[0]), v(g_out.push[1])};
     if (g_stand_down[0] != 0) push[0] = push[1] = Vec3{0, 0, 0};
@@ -175,7 +194,7 @@ void pose() {
     // wall on or off; not while a controller sleeps, the hand is docked on the gun, or the app places it
     if (!switches::off("solids") && !bridge::flag(bridge::S_LEFT_ASLEEP) && !bridge::flag(bridge::S_RIGHT_ASLEEP) && !puppet::on())
         for (int i = 0; i < 2; ++i) {
-            if (i == 0 && leftgrip::docked() != leftgrip::Part::NONE) { solids::push_out(fingermath::V{0, -1000, 0}, 0.0f); continue; }
+            if (held[i] || (i == 0 && leftgrip::docked() != leftgrip::Part::NONE)) { solids::push_out(fingermath::V{0, -1000, 0}, 0.0f); continue; }
             const wallmath::V hm = wallmath::hand_middle(g_arms[i], g_palm_m);
             const fingermath::V out = solids::push_out(fingermath::V{hm.x + push[i].x, hm.y + push[i].y, hm.z + push[i].z}, solids::HAND_R_M);
             push[i] = push[i] + Vec3{out.x, out.y, out.z};
@@ -184,7 +203,6 @@ void pose() {
         g_expect[i] = wrist[i] + push[i];
         const float amount = length(push[i]);
         if (amount < MIN_PUSH_M || amount > MAX_PUSH_M) { g_expect[i] = wrist[i]; push[i] = Vec3{0, 0, 0}; continue; }
-        leftgrip::find_hand_iks();
         MO* ik = i == 0 ? leftgrip::ik_left() : leftgrip::ik_right();
         MO* target = field_obj(ik, "Target");
         Vec3 tp{};
@@ -194,6 +212,8 @@ void pose() {
             continue;
         }
         jointwriter::ask_hand_target(jointwriter::Owner::Wall, ik, tp + push[i], tq);
+        g_asked[i] = tp + push[i];
+        g_ask[i] = true;
         g_pushing = true;
     }
     if (g_show) draw(g_arms, push);
@@ -210,6 +230,17 @@ void after_flush() {
         if (joint_position().value(g_hand[i], &drawn, sizeof drawn) && finite(drawn)) ride[i] = length(drawn - g_expect[i]);
     }
     ++g_frames;
+    // F-592: did the push arrive? Asked of the IK target itself: elsewhere = another part's ask was the one written (its right);
+    // there, and the hand not on it = the arm fell short
+    for (int i = 0; i < 2; ++i) {
+        if (!g_ask[i]) continue;
+        ++g_asks[i];
+        MO* target = field_obj(i == 0 ? leftgrip::ik_left() : leftgrip::ik_right(), "Target");
+        Vec3 at{}, drawn{};
+        if (target == nullptr || !tf_position().value(target, &at, sizeof at) || !joint_position().value(g_hand[i], &drawn, sizeof drawn)) continue;
+        if (length(at - g_asked[i]) > SAME_PLACE_M) ++g_taken[i];
+        else if (length(drawn - at) > MISS_M) ++g_missed[i];
+    }
     if (g_pushing) {
         ++g_touch_frames;
         g_ride_max = std::max(g_ride_max, std::max(ride[0], ride[1]));
@@ -232,6 +263,10 @@ void after_flush() {
         if (g_touch_frames != 0)
             LOGI("%s wall: in the last %.0f s the hands were held apart in %d of %d pictures; the biggest push %.1f cm; the drawn wrist was at most %.2f cm from where the sums put it", TAG,
                  now - g_report_at, g_touch_frames, g_frames, g_push_max * 100.0f, g_ride_max * 100.0f);
+        if (g_asks[0] + g_asks[1] != 0)
+            LOGI("%s wall: did the pushes arrive: left %d asked, %d placed by another part, %d fell short; right %d, %d, %d", TAG,
+                 g_asks[0], g_taken[0], g_missed[0], g_asks[1], g_taken[1], g_missed[1]);
+        for (int i = 0; i < 2; ++i) g_asks[i] = g_taken[i] = g_missed[i] = 0;
         g_report_at = now;
         g_touch_frames = g_frames = 0;
         g_ride_max = g_push_max = 0.0f;
```

The same diff as a file, with the patched copies and the compile script: `~/github-backups/staging/visceral-re8-vr/reader-2026-12-25/f592/` (not committed).
