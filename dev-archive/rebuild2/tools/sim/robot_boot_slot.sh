#!/usr/bin/env bash
# robot_boot_slot.sh -- rebuild 2 (2026-12-05): as robot_boot.sh, but loads a SLOT of the Load Game list instead of the
# autosave: `robot_boot_slot.sh 1` = the first slot under "Auto Save" (2026-12-05: slot 1 is "Village - Church", the
# LEMI in hand). 2 s between the stick steps (KNOWN.md: every step lands then). puppet.py run must be going. The game
# must not be running already (it starts a second copy otherwise: seen 2026-12-05).
S="$(cd "$(dirname "$0")" && pwd)"; G="/c/Steam/steamapps/common/Resident Evil Village BIOHAZARD VILLAGE"; SLOT="${1:-1}"
nap() { python -c "import time; time.sleep($1)"; }
if tasklist 2>/dev/null | grep -qi "re8.exe"; then echo "NOT STARTED: Village is already running"; exit 2; fi
# 2026-12-31: started without them, it sat at the title for a minute and stopped there: the hands press the menu buttons
if [ "$SLOT" != "you" ] && ! powershell -NoProfile -Command "if (Get-CimInstance Win32_Process | Where-Object { \$_.CommandLine -match 'puppet\.py\"? run' -and \$_.Name -like 'py*' }) { 'hands' }" | grep -q hands; then
  echo "NOT STARTED: the robot's hands are not running (puppet.py run, in the background, first)"; exit 7; fi
# 2026-12-11: one stick step too many in the main menu (New Game sits two above Continue, Load Game one) started a New
# Game, whose autosave wrote over the Auto Save slot. So the whole save folder is copied away before every start.
SAVES="$(ls -d /c/Steam/userdata/*/1196590/remote/win64_save 2>/dev/null | head -1)"
if [ -n "$SAVES" ]; then KEEP="/d/claude video game stuff/save-backups/village-robot-starts/$(date +%Y-%m-%d_%H-%M-%S)"; mkdir -p "$KEEP" && cp -a "$SAVES/." "$KEEP/" && echo "saves copied away first"; fi
# 2026-12-21 (memory named-saves-every-game): a NAME (savelib.py list) instead of a number puts that named save into
# Load Game slot 1 and loads slot 1, so the run starts where the name says whatever Tefa did with the slots since.
# The save folder's hashes are kept beside it (savelib.py same <file> afterwards says what the run changed).
case "$SLOT" in [a-z]*) if [ "$SLOT" != "you" ]; then python "$S/savelib.py" put "$SLOT" 1 || exit 5; SLOT=1; fi;; esac
python "$S/probe.py" in >/dev/null 2>&1   # mainmenu.py asks the game through it (out again at the session's end: probe.py out)
python "$S/savelib.py" hashes --json > "$S/__pycache__/saves_before.json" 2>/dev/null
python "$HOME/github-backups/_lanes-next-wt/plugins/lanes/tools/vrbench/vrbench.py" start "$(cygpath -w "$G/re8.exe")" | tail -1
# 2026-12-16: VR Bench's start was refused (another session's game lock) and the game started anyway: the robot's hands
# never reached it and they hung down. Without VR Bench on, the game is not started.
if [ ! -f "$(cygpath -u "$LOCALAPPDATA")/VRBench/enabled" ]; then echo "NOT STARTED: VR Bench did not switch on (the line above says why), so the robot's hands could not reach the game."; exit 4; fi
# 2026-12-24: REAL=1 = the real headset lying awake on the desk (no pretend one); puppet.py must run with PUPPET_HEAD=real.
if [ "${REAL:-0}" = 1 ]; then
  python "$HOME/github-backups/visceral-re8-vr/dev-archive/native/tools/sim/headset_up.py" 20 | tee /dev/stderr | grep -q "^UP" || { echo "NOT STARTED: the headset does not answer"; exit 6; }
  powershell -NoProfile -Command "\$env:SteamAppId='1196590'; Start-Process -FilePath '$(cygpath -w "$G")\re8.exe' -WorkingDirectory '$(cygpath -w "$G")'"
else
  powershell -NoProfile -Command "\$env:SteamAppId='1196590'; \$env:XR_RUNTIME_JSON=\"\$env:LOCALAPPDATA\Programs\OpenXR-Simulator\openxr_simulator.json\"; Start-Process -FilePath '$(cygpath -w "$G")\re8.exe' -WorkingDirectory '$(cygpath -w "$G")'"
fi
nap 8; n=0; until grep -aq "textures have been setup" "$G/re2_framework_log.txt" 2>/dev/null || [ $n -ge 60 ]; do nap 2; n=$((n+1)); done
# 2026-12-13 (Tefa: "for the evp test let me drive all the menus into gameplay. keyboard still is not responding"):
# SLOT "you" = no menu steps at all: Tefa drives the menus with the keyboard, the robot's hands are NOT running yet (the
# pretend controllers, rewritten every 10 ms, kept the game on "controller" so the keyboard barely answered). Waits until
# the mod logs a gun in hand (up to 10 minutes), then hands back to evp_start.bat, which starts the hands and the app.
if [ "$SLOT" = "you" ]; then
  echo "Drive the menus yourself into play (keyboard). The hands and the app come on by themselves once a gun is in hand."
  n=0; until grep -aq "visceral-re8\] gun:" "$G/re2_framework_log.txt" 2>/dev/null || [ $n -ge 300 ]; do nap 2; n=$((n+1)); done
  grep -aq "visceral-re8\] gun:" "$G/re2_framework_log.txt" && echo "in play, a gun in hand" && exit 0
  echo "No gun in hand after 10 minutes"; exit 3
fi
nap 28
# 2026-12-25: every step in the menus looks first (mainmenu.py asks the game which line is lit): the blind stick steps that stood
# here began a NEW GAME twice (2026-12-22, 2026-12-25).
python -B "$S/mainmenu.py" "$SLOT" || { echo "NOT in play: the menus stopped, see the line above"; exit 3; }
nap 32
python "$S/puppet.py" tap a >/dev/null; nap 8            # chapter card
grep -a "visceral-re8\] gun:" "$G/re2_framework_log.txt" | tail -1 | cut -c58-200
grep -aq "visceral-re8\] gun:" "$G/re2_framework_log.txt" && echo "in play, a gun in hand" || echo "NOT in play with a gun (look at the simulator's window)"
