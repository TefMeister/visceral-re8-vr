#!/usr/bin/env bash
# robot_boot_slot.sh -- rebuild 2 (2026-12-05): as robot_boot.sh, but loads a SLOT of the Load Game list instead of the
# autosave: `robot_boot_slot.sh 1` = the first slot under "Auto Save" (2026-12-05: slot 1 is "Village - Church", the
# LEMI in hand). 2 s between the stick steps (KNOWN.md: every step lands then). puppet.py run must be going. The game
# must not be running already (it starts a second copy otherwise: seen 2026-12-05).
S="$(cd "$(dirname "$0")" && pwd)"; G="/c/Steam/steamapps/common/Resident Evil Village BIOHAZARD VILLAGE"; SLOT="${1:-1}"
nap() { python -c "import time; time.sleep($1)"; }
flick() { python "$S/puppet.py" set lstick=0,$1 >/dev/null; nap 0.03; python "$S/puppet.py" set lstick=0,0 >/dev/null; nap 2; }
if tasklist 2>/dev/null | grep -qi "re8.exe"; then echo "NOT STARTED: Village is already running"; exit 2; fi
# 2026-12-11: one stick step too many in the main menu (New Game sits two above Continue, Load Game one) started a New
# Game, whose autosave wrote over the Auto Save slot. So the whole save folder is copied away before every start.
SAVES="$(ls -d /c/Steam/userdata/*/1196590/remote/win64_save 2>/dev/null | head -1)"
if [ -n "$SAVES" ]; then KEEP="/d/claude video game stuff/save-backups/village-robot-starts/$(date +%Y-%m-%d_%H-%M-%S)"; mkdir -p "$KEEP" && cp -a "$SAVES/." "$KEEP/" && echo "saves copied away first"; fi
python "$HOME/github-backups/_lanes-next-wt/plugins/lanes/tools/vrbench/vrbench.py" start "$(cygpath -w "$G/re8.exe")" | tail -1
powershell -NoProfile -Command "\$env:SteamAppId='1196590'; \$env:XR_RUNTIME_JSON=\"\$env:LOCALAPPDATA\Programs\OpenXR-Simulator\openxr_simulator.json\"; Start-Process -FilePath '$(cygpath -w "$G")\re8.exe' -WorkingDirectory '$(cygpath -w "$G")'"
nap 8; n=0; until grep -aq "textures have been setup" "$G/re2_framework_log.txt" 2>/dev/null || [ $n -ge 60 ]; do nap 2; n=$((n+1)); done
nap 28
python "$S/puppet.py" tap a >/dev/null; nap 5            # title -> main menu (Continue is lit)
flick 1                                                  # up: Load Game
python "$S/puppet.py" tap a >/dev/null; nap 4            # the list, Auto Save lit
i=0; while [ $i -lt "$SLOT" ]; do flick -1; i=$((i+1)); done
python "$S/puppet.py" tap a >/dev/null; nap 3            # "Load selected saved data?" Yes is lit
python "$S/puppet.py" tap a >/dev/null; nap 38           # load
python "$S/puppet.py" tap a >/dev/null; nap 8            # chapter card
grep -a "visceral-re8\] gun:" "$G/re2_framework_log.txt" | tail -1 | cut -c58-200
grep -aq "visceral-re8\] gun:" "$G/re2_framework_log.txt" && echo "in play, a gun in hand" || echo "NOT in play with a gun (look at the simulator's window)"
