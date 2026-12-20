# 2026-12-20 Gold Digger (visceral-re8-vr): every close of the game crashes at the same spot

Gold Digger read every shelf of this game (2,561 items: crashes 69, logs 711, other 546, performance 480, hands 366,
runs 160, jitter 158, menus 46, optimizer 17, guns 7, first-person 1) on Tefa's /gd, 2026-12-20 evening. Most were
repeats or working data files. What is new:

## 1. Every close since 2026-12-05 is a crash at re8.exe+0x4BCD803 `[measured 2026-12-20, 69 dumps]`
The crashes shelf holds 69 `reframework_crash.dmp` copies from 2026-12-05 to 2026-12-20 (each a different file; the
live one was rewritten 2026-12-20 16:35). Every one reads: `0xC0000005 ... in re8.exe+0x4BCD803, reading address 0x0
(a null pointer)`, Steam still loaded. Per day: 12-05 3, 12-06 6, 12-09 8, 12-10 1, 12-11 9, 12-12 1, 12-14 3,
12-16 10, 12-17 14, 12-18 1, 12-19 10, 12-20 3.
REFramework's log of the 16:35 one (`re2_framework_log.prev.txt`): `Failed to sync actions: XR_SESSION_NOT_FOCUSED`,
the OpenXR session STOPPING (states 6, 1, 8), `D3D12 resize buffers called` with a callstack through re8.exe and
DINPUT8 (REFramework), `Reset!`, `VR: on_device_reset`, REFramework re-initialising DirectX 12, then the crash and
`Attempting to write dump`. So it is the game's close: the VR session stops, the swap chain is resized, REFramework
resets its device, and the game reads a null pointer.
- **Correction:** `modding-notes/2026-12-14b-re8-140-part-moves-built-and-measured.md` lines 103-104 say livecheck's
  "crashed after 422 s" at a window close was "the close, not a crash". It IS a crash, at the close, every time
  `[measured]`. Harmless for play as far as is known, but anything the game or our plugin writes at exit after that
  point is lost, and a crash costs a dump each time.
- Proposed board row (PD): read re8.exe+0x4BCD803 (what object is null on a device reset during shutdown); try the
  close order (our plugin letting go of the VR session before the window closes, or REFramework's own quit path)
  and see whether the dump stops. Before 2026-12-05 no such dumps reached the shelves (the source may simply have
  been added then: not known).

## 2. A half-written zones file was read twice `[measured, n=2]`
`[JSON] Failed to load file visceral_re8/zones.json: parse error at line 1, column 1 ... unexpected end of input`
on 2026-12-01 23:17 and 2026-12-11 12:47 (and `scriptbody-off.json` the same way on 2026-12-05 23:44): an empty file
read while (or just after) something was writing it. If the poser apps write it in place, writing to a temporary file
and renaming it would end that. Low priority.

## 3. Checked and already fine
- `call off: app.WeaponGunCore.reload takes 0 parameters, 1 were expected` (2026-12-19 19:38, ammo.cpp): the game's
  reload ran fine in the 2026-12-20 00:53 run (`the game's reload(): loaded`); nothing to do.
- Hands: the Ghost Hand reports with a 12-frame hand lag are all from one batch re-made on 2026-12-10 18:57 from old
  logs, not live runs: not evidence.
- Jitter: two reports (12-03, 12-06) blame stale head poses from the runtime; the rest had no head movement.
- runs, menus, optimizer, guns, first-person, performance, other (working data files): nothing new.
