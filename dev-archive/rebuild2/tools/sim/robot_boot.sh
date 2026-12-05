#!/usr/bin/env bash
# robot_boot.sh -- rebuild 2: start Village on the OpenXR Simulator with VR Bench on and drive into the newest save,
# never bringing the game's window forward (2026-12-02; b178's drive.sh was the reference). puppet.py run must be going.
S="$(cd "$(dirname "$0")" && pwd)"; G="/c/Steam/steamapps/common/Resident Evil Village BIOHAZARD VILLAGE"
nap() { python -c "import time; time.sleep($1)"; }
# 2026-12-05: never a second copy (a close that had not worked left the game up, and this started another on top)
if tasklist 2>/dev/null | grep -qi "re8.exe"; then echo "NOT STARTED: Village is already running"; exit 2; fi
python "$HOME/github-backups/_lanes-next-wt/plugins/lanes/tools/vrbench/vrbench.py" start "$(cygpath -w "$G/re8.exe")" | tail -1
powershell -NoProfile -Command "\$env:SteamAppId='1196590'; \$env:XR_RUNTIME_JSON=\"\$env:LOCALAPPDATA\Programs\OpenXR-Simulator\openxr_simulator.json\"; Start-Process -FilePath '$(cygpath -w "$G")\re8.exe' -WorkingDirectory '$(cygpath -w "$G")'"
nap 6; n=0; until grep -aq "textures have been setup" "$G/re2_framework_log.txt" 2>/dev/null || [ $n -ge 60 ]; do nap 2; n=$((n+1)); done
nap 28
python "$S/puppet.py" tap a >/dev/null; nap 4            # title -> main menu
python "$S/puppet.py" tap a >/dev/null; nap 4            # Continue -> "Load most recent saved data?"
python "$S/puppet.py" set lstick=0,1 >/dev/null; nap 0.5; python "$S/puppet.py" set lstick=0,0 >/dev/null; nap 1   # Yes
python "$S/puppet.py" tap a >/dev/null; nap 30           # load
python "$S/puppet.py" tap a >/dev/null; nap 8            # chapter card
grep -a "visceral-re8\] gun:" "$G/re2_framework_log.txt" | tail -1 | cut -c58-200
grep -aq "visceral-re8\] gun:" "$G/re2_framework_log.txt" && echo "in play, a gun in hand" || echo "NOT in play with a gun (look at the simulator's window)"
