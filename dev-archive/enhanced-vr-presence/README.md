# Enhanced VR Presence (step 1, the proof)

One desktop window for the fine work that cannot be done well in the headset (Tefa's name and idea, 2026-12-05).
Step 1: a fly camera on the monitor, puppet mode, and ONE move on a slider, the LEMI's magazine insert.

- Design, plan and what was measured: `modding-notes/2026-12-05-enhanced-vr-presence-design.md`, `2026-12-05b-...`, `2026-12-05c-...`.
- The game half is Visceral RE8 itself: `dev-archive/rebuild2/native/src/puppet.h` (b206 and later).
- Build: `build.bat` (the C# compiler that ships with Windows), then `dist\EnhancedVRPresence.exe`.
  `--selftest <folder>` checks the file rules in a stand-in folder; `--quiet` opens without taking the keyboard.
- `kit\` holds copies of the poser family's look and JSON reader (the one copy lives in hand-poser-vr\kit).
- It lives here until Tefa names its own private repo.

How to use it: start Village in VR mode (the OpenXR Simulator, or the headset on the desk), take the LEMI out, start the
window. "Magazine insert" puts the magazine in the left hand at the mouth of the well; the slider and the step buttons
go through its 60 frames; LET GO seats it. FLY lets the camera leave the head: drag on the pad to look, W A S D Q E to
move (Shift = slow), "Look at the gun" for a close view, "round" to go round it. Closing the window puts everything back.
