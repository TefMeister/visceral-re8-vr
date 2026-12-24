# 2026-12-24: the reload tests on the real headset (b309), nobody wearing it

Build PC, /lm, 17:19 to 17:36, the Quest 3 awake on the desk through Virtual Desktop, VR Bench's hands, the church save
(`church-lemi`). b309 unchanged. Asked by Tefa: "anything you can check yourself in the real headset please". Until today
these had only run on the pretend headset. Logs and two pictures: `dev-archive/recon/2026-12-24-real-headset-checks/`.

All `[verified-live 2026-12-24, real headset, n=1]`:

| What | Tool | Result |
| --- | --- | --- |
| RE8-222 magazine out and in, all ten magazine guns | `maground.py` | PASS 10 of 10 |
| RE8-223 an empty gun needs its rack: M1911, V61, USM-AI, STAKE, Samurai Edge, WCX, Dragoon, SYG-12, LEMI | `rackround.py` | PASS 9 of 9 (these nine had not been re-run on b309) |
| RE8-223 the pump is due after a shot: M1897, W870 | `pumpround.py` | PASS |
| RE8-223 the F2's bolt by the right hand, empty and with rounds | `boltrightround.py [rounds]` | PASS |
| RE8-250 a held magazine (M1911) or shell (M1897) stays in the hand to 0.93 m from the shoulder | `heldfar.py` | PASS, 0.0 and 0.1 cm change |
| RE8-222 the dropped magazine lies on the floor (LEMI) | `floorround.py` | PASS |

- The log has no exception after the load (the three known ones at 17:20:39, when the player object is swapped).
- The save slots are the same by hash; only the game's system file changed, as at every start. Tefa's learned holds put back.
- NOT checked here: a shell into the loading port, how anything FEELS, frame times. The kept rounds are still one pot (F-539).
- The smooth pale shapes over the hand and forearm in the pictures are the finger-shape display (`fingerwall.txt`, last number
  1, set 2026-12-22 for the Spheres tab), not a fault. A wear with it on shows them too.

## The tools

`REAL=1 robot_boot_slot.sh church-lemi` starts on the real headset (it asks first whether one answers); `PUPPET_HEAD=real` for
`puppet.py run` and the tests puts the hands against the real headset's place, read from the mod's state file (the room's zero
point is at the headset there, not on the floor). Without the two switches everything is as before.
