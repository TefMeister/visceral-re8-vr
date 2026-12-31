#!/usr/bin/env bash
# reloadsuite.sh -- every reload check of rebuild 2 in one go, one line each (2026-12-24). About 14 minutes.
#   bash reloadsuite.sh [out file] [short]   the last line of each test in the out file, its whole text beside it in <out>.d/
#   RESUME=1 bash reloadsuite.sh <out file>   after a broken-off run ON THE SAME LIBRARY: what passed stays, the rest is played (2026-12-31)
# `short` (about 14 minutes) = one gun of each kind, the holsters and B, for a change that does not touch the reload itself.
# Needs Village in play on the OpenXR Simulator (probe.py in before the start, puppet.py run, robot_boot_slot.sh church-lemi) and
# evp.py run. Stops when the game is gone.
S="$(cd "$(dirname "$0")" && pwd)"; OUT="${1:-$S/__pycache__/reloadsuite.txt}"; mkdir -p "$OUT.d"; [ "${RESUME:-0}" = 1 ] || : > "$OUT"
run() { tasklist 2>/dev/null | grep -qi "re8.exe" || { echo "STOPPED: Village is gone before: $*" >> "$OUT"; exit 1; }
        [ "${RESUME:-0}" = 1 ] && grep -qE "^[0-9:]+  $* +PASS" "$OUT" && return
        local f="$OUT.d/$(echo "$*" | tr ' ' '-').txt"; python -u "$S/$1.py" "${@:2}" > "$f" 2>&1
        printf '%s  %-24s %s\n' "$(date +%H:%M:%S)" "$*" "$(grep -E '^(PASS|FAIL)|of [0-9]+ pass|NOT|no ' "$f" | tail -1 | cut -c1-200)" >> "$OUT"; }
if [ "${2:-}" = short ]; then
  run playround bombhip 1042576120   # first: a gun given later takes the left hip's quick slot
  run spareround M1911; run caseround M1897; run rackround LEMI empty; run rackround SYG-12 empty; run pumpround W870; run boltrightround
  run maground LEMI F2; run potround swap; run playround holsters; run playround bhold; run playround tabletpick; run playround trip; run playround menus; run playround menubutton 12
  echo "DONE" >> "$OUT"; exit 0
fi
run spareround M1911
run caseround M1897
run caseround W870
run rackround LEMI empty
for g in M1911 V61 USM-AI STAKE Samurai WCX Dragoon SYG-12; do run rackround $g; done
run pumpround M1897
run pumpround W870
run boltrightround
for g in handcannon gm79 wolfsbane; do run breechround $g; done
run maground
run potround
echo "DONE" >> "$OUT"
