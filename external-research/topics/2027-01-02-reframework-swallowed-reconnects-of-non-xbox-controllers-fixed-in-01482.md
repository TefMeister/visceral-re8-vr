# REFramework swallowed the reconnect of every controller that is not an Xbox one; fixed in nightly 01482, ours is 01451

**Status:** 🆕 new · **Priority:** low. Nothing of ours is known to depend on it. It is one more reason for the rule
"when the base is swapped, take a recent nightly", and a trap to know about when a gamepad or a pretend gamepad is
plugged in while the game runs.

Read online on 2027-01-02 (commit messages and the changed lines). Nothing downloaded, nothing run.

## What it was

- Since 2025-03-13 (`771e6877`, "Fix major stuttering caused by USB events") REFramework filters the Windows messages
  that say "a device was plugged in or taken out" before the game sees them, because some RE Engine games list all
  their controllers again on every such message and stutter `[reported 2027-01-02]`.
- The filter let only Xbox-type controllers through (the XUSB device class). A DualShock 4, a DualSense and most
  Bluetooth controllers are of the general HID class, so the game never heard that one of those came back: it worked
  at launch and stayed dead after a reconnect until the game was restarted `[reported 2027-01-02]`. Seen by the author
  in DMC5 with a virtual DualShock 4; it works without REFramework and with the old v1.5.9.1 release.
- Fixed on 2026-12-29 (`f9bd6498`, "Let HID controllers reconnect"), first in **nightly 01482** (2026-12-30): the
  arrival and removal of HID devices are passed on too, everything else stays filtered. A new test
  (`3cae8e96`) counts how often the game lists its controllers after such a message; the commit says it failed in all
  20 supported games before the fix and passes in all 20 after `[reported 2027-01-02]`.

## What it means for us

- Our installed base for Village is nightly 01451 (2026-11-23), and the `pd-upscaler` branch build used by the RE2
  family is older still (branch head 2026-10-11): both are after the 2025 filter and before this fix, so both have
  the fault `[inferred-static 2027-01-02: from the dates and the one changed line, our installed files were not read]`.
- The headset's controllers do not go through this path (they come from the VR runtime, not from Windows device
  messages), so play in VR is not touched `[hypothesis]`.
- Where it can bite: a real gamepad of the PlayStation or Bluetooth kind that drops out and comes back mid-session,
  and any helper that creates a pretend gamepad **after** the game has started. A pretend pad of the Xbox kind was
  always let through; one of the DualShock kind was not `[hypothesis: which kind each of our helpers creates was not
  checked in this pass]`. A "the pad is dead after I reconnected it" report on the flat screen is this fault first,
  before anything of ours is suspected.
- The fix changes one condition in `src/REFramework.cpp` (`is_device_controller`); no plugin API, no Lua API, no VR
  code changed, so it cannot break our plugins or scripts `[inferred-static 2027-01-02]`.

## The rest of the week upstream (2026-12-23 to 2027-01-02), for the record

- `b50785fc` / #1930 (2026-12-23, nightly 01481): the type dumper no longer mistakes a set-up loop for an array read
  (Monster Hunter Stories 3). A reversing script only; not in the installed files `[reported 2027-01-02]`.
- Open pull requests, none merged, all still moving: #1920 (keeps an object's other hooks when one is removed, the
  loose-file loader's cache clear; now with praydog's own tests and a guard on top), #1921 (one crash dump per
  faulting place instead of one per retry), #1926 (guards around type look-ups; praydog: not ready, it breaks the
  newest games and fails a test in the 13 older ones, ours among them), #1927 (the order in which C# plugins are
  taken down) `[reported 2027-01-02]`. #1920 is the one that matters to us: our plugin and our scripts hook several
  methods on the same objects.
- Issue #1934 (2026-12-31) asks for the Nexus pages to be fed from the nightlies and gives their age: the RE8 page is
  at 1.470 from April 2023, the RE7 page at 1.2 from September 2022 `[reported 2027-01-02]`. So a player who installs
  REFramework from Nexus has none of the fixes our notes name. Our install texts should keep pointing at the nightly
  page, never at Nexus.
- Issue #1935 (2026-12-31) asks for the nightly's downloads to carry the build number in the file name; today every
  nightly's files are called the same, so a saved copy must be labelled by us `[reported 2027-01-02]`.

## Sources

- praydog/REFramework commits `f9bd6498`, `3cae8e96`, `b50785fc`, `771e6877`; pull requests #1920, #1921, #1926,
  #1927; issues #1934, #1935.
- praydog/REFramework-nightly, release nightly-01482 (2026-12-30).
