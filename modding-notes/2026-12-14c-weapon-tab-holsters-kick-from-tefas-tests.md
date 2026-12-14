# 2026-12-14c: the Weapon tab along the gun, the Holsters tab, the kick that never ended, the real shot

Build PC, `/ms` claim, Opus. Tefa at the monitor, Village on the OpenXR Simulator with the robot's hands ("Village EVP
test"), going through the 2026-12-13 test list. Builds b235 to b239. Enhanced VR Presence rebuilt five times.

## What was tried, what Tefa saw

| ID | What | Built | Tefa's words / result |
| --- | --- | --- | --- |
| RE8-127 | Weapon tab: roll reversed, move up/down and back/forward swapped; ALL WEAPONS out; RESET ALL to the top-right corner | b235: `visceral_re8_aim.lua` turns and moves about the GUN's own axes; app | "2 yep 3 works as it should ... 4 works!", size "25 yes". CLOSED. `[verified-live 2026-12-14, Tefa, n=1]` |
| RE8-149 | Weapon tab sliders laggy | b236: `aim_live.json` (the weapon in hand only) read 30 times a second | "2 works really well" `[verified-live 2026-12-14, Tefa, n=1]` |
| (app) | the hand's tilt/turn/roll buttons cut off | on a row of their own under the six nudges, 76 px wide | "3" row fine; asked why grey (see below) |
| F-441 | Holsters tab: the pouch's yellow ball and the open zone's blue ball took turns | app: one sphere owner, the tab opened last | "2 yes" FIXED |
| RE8-155 | fly round while the pouch stays at Ethan's head | b237: `reload.cpp pouch_room` holds the head pose while the fly switch is on | "3 wow it does yes! perfect" `[verified-live 2026-12-14, Tefa, n=1]` |
| RE8-156 | Holsters tab: AS IT WAS -> RESET ALL top right; per-row UNDO / REDO / RESET | app | "4 works!" |
| RE8-128 | where the pouch sits | (no change) | "it sits well where it is" (Tefa's tuned spot is the right one). CLOSED |
| F-442 | the gun shook for seconds after FIRE / PLAY SLOW, and without end after RT PRESS | b238: `fireclip.cpp`, a round of the firing clip is one shot; a clip back at its start is a new shot only with a fresh trigger | "3 nothing is shaking at all" FIXED |
| RE8-161 | kick panel: ALL WEAPONS not needed; sliders grey on some frames | app: no ALL WEAPONS, sliders on every frame, a slider moved on a non-key frame makes it a key | "2 works 3 works" (every frame works) |
| F-443 / RE8-163 | PLAY SLOW sometimes "super quick"; the kick shook BEFORE the flash, not with the recoil | b239: the shot's clips learned as a SET; clips under 20 frames never taken for the shot while none is learned; PLAY SLOW / FIRE pressed during a slow shot put the game's speed back first | built, installed, NOT tried |

## The measurements

- **The Weapon tab's axes** (evp_state.json gun_w before / after MOVE UP 5 cm, then MOVE FORWARD 5 cm, the robot's hold
  `puppet.py hold village`): controller up = the gun -4.96 cm along its barrel (Tefa: "towards me - so back"); controller
  forward = the gun +4.87 cm up (Tefa: "went up"). REFramework's `RE8VR.cpp` places the hand at (camera * controller) *
  rotation_offset and moves it by (camera * controller) * position_offset, so the old script worked in the controller's
  frame. The right hand's rotation times the inverse of praydog's OpenXR offset gave the measured controller frame to
  0.0001. The gun in the controller frame (LEMI): quaternion -0.1000 0.7394 -0.6643 -0.0437 (kept as the fallback).
  The new maths was checked on those numbers before it shipped: UP 5 -> 5 cm up, FORWARD 5 -> 5 cm along the barrel,
  RIGHT 5 -> 5 cm right; +pitch tips the barrel up, +yaw left, +roll the top left. `[measured]` `[verified-numerically]`
- **The shaking** (evp_state.json, 4 samples a second): the right hand swinging about ±11 mm and ±3 degrees along one
  line, the robot's controller still (puppet_cmd.json: rt 0, wobble 0), the camera still. kick.json written with zero keys
  for 3046: the hand still at once (0.0 mm); taken away: 20 mm a sample again. So the kick, replaying: the gun's firing
  clip stays on layer 0 and goes round again with no trigger. `[measured]`
- **The clips** (the log, 14:10-14:11): the LEMI fires on clip 1 or clip 2 (42 frames); a clip 5 (10 frames) can start
  first. PLAY SLOW caught clip 5 at 14:10:29 (over 0.04 s later at 5 %). At 14:11:38 FIRE was pressed while the 14:11:31
  slow shot still ran: the state went to idle without slow_end, so the next slow read 0.05 as "the scale before" and put
  the game back to 5 %. `[measured]`

## Answers given

- The tilt / turn / roll buttons (and the six nudges) are grey unless the main slider stands on a key frame of a part's
  move: they move that key. Tefa's RE8-154 plan replaces them with sliders that are always there.
- FIRE is the frame-by-frame shot (held on its first frame, stepped with the main slider); PLAY SLOW plays it slowed;
  RT PRESS fires a normal shot. Tefa saw FIRE as "stages", which is what it is for.
- GAME MENUS did not tip the view with FLY off (F-440 stays open: seen once, probably after FLY AROUND was used).
- A left click in MOVE AROUND may have fired the gun (Tefa's guess). Not yet a fault: asked to say if it happens again.

## Waiting

- RE8-150..154, the hand tuning grown (every spot, the magazine in hand, the spare, the hand across a zone frame by frame,
  the hand-place sliders always there): Fable design first, Wednesday 2026-12-16.
- RE8-160: the weapon holsters (shoulders, hips) back in rebuild 2, on the Holsters tab. Tefa: "yes please if can be done
  with Opus". Not started.
- RE8-129 (can the muzzle flash be seen together with the slide and the hands during PLAY SLOW?) still unanswered; asked
  again with b239.
- The rest of the 2026-12-13 list from test 5 on.
