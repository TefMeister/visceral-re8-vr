Description


Two small, separate things for Resident Evil Village in VR. Each is one script and works without the other.

1. Both eyes the same: when REFramework draws with Single Frame Multipass, one eye gets the game's automatic brightness and the other does not, so one eye is brighter, with a golden veil over it. This gives both eyes the same exposure.

2. Give items: weapons, ammo and items into your inventory on demand, for testing. You can use the buttons in the REFramework menu, or let your AI do it: hand it the file "FOR THE AI.md" from this zip.

Caution: this is work in progress and made for testing. VR can cause motion sickness and discomfort; stop and rest if you feel unwell.


Installation instructions


STEP 1 - What you need first

1.1  Resident Evil Village (Steam) with praydog's REFramework installed and working. Single Frame Multipass is in the pd-upscaler (DLSS) version; that is the one this was tested on (build 76298bd).

1.2  In the REFramework menu > VR, the rendering technique on Single Frame Multipass.


STEP 2 - These scripts

2.1  Copy the "reframework" folder from this zip into the game folder (the folder that contains re8.exe) and say yes to merging folders.

2.2  Only want one of the two? Copy only that file into reframework/autorun:
     re8_eyes_the_same.lua   the eye fix
     re8_give_items.lua      the item giving

2.3  Start the game.


STEP 3 - Before you give yourself anything

3.1  Make a copy of your save folder, or use a save you do not care about. Given items are saved with the game like any others.


Settings


In the REFramework menu, under Script Generated UI:

"RE8: both eyes the same"
On: untick it to see the fault again, to compare.
Exposure: higher is darker. 6.4 is the start value and suits outdoors; indoors it can look a bit dark, 5.0 is closer to the game's own there.
Per-area colour tint off: takes the game's colour tint away. Taste, not part of the fix.

"RE8: give items (testing only)"
Every gun, Ammo, and Bigger case. Guns need room: if some did not fit, make the case bigger and press Every gun again. Not even the biggest case holds all 16; about 12 fit. The line under the buttons says what happened.


Good to know


The automatic brightness is off while the fix is on, so the picture no longer adapts when you walk from a dark room into the light. That is what makes the eyes match.

A gun you give yourself comes empty. The ammo has to be in the inventory too.

Some bonus guns (USM-AI, Rocket Pistol, Handcannon PZ, Dragoon, WCX) were gone again after loading a save in our earlier tests. If that happens, just give them again.

Both were tested on a pretend headset with this REFramework version. The eye fix in its first form was also worn in a real headset; the item giving was not.


UNINSTALL


Delete these from the game folder:

reframework/autorun/re8_eyes_the_same.lua
reframework/autorun/re8_give_items.lua
reframework/data/re8_eyes_the_same.json
reframework/data/re8_give.txt
reframework/data/re8_give_result.txt


Shout outs


praydog - REFramework and its VR mode, which all of this runs on

If someone should be credited here and is not, get in touch and it will be fixed as soon as possible.

Made by Tefa and Claude, from the Visceral RE8 VR mod.
