#!/usr/bin/env bash
# closetest.sh -- does close-game.ps1 ask the right window? With a stand-in program, no game (closetest.cpp). Run by hand after a change there:
#   bash dev-archive/rebuild2/tools/closetest.sh [another close-game.ps1]
HERE="$(cd "$(dirname "$0")" && pwd)"
PS1="${1:-$HERE/close-game.ps1}"
W="$(mktemp -d)"; NAME=re8_closetest_$$
g++ -std=c++20 -O1 -mwindows -static -o "$W/$NAME.exe" "$HERE/closetest.cpp" || { echo "closetest: does not compile"; exit 1; }
bad=0
try() {   # windows, wanted words, wanted exit
    "$W/$NAME.exe" "$1" & local pid=$!
    sleep 1
    local said; said="$(powershell -NoProfile -ExecutionPolicy Bypass -File "$(cygpath -w "$PS1")" -Name "$NAME" -WaitSeconds 5)"; local code=$?
    if [[ "$said" == *"$2"* && $code == "$3" ]]; then echo "ok    $1: $said"; else echo "FAIL  $1: '$said' (exit $code), wanted '$2' (exit $3)"; bad=1; fi
    wait $pid 2>/dev/null            # the one left alone ends by itself after 25 s
}
try both "closed: clean" 0
try game "closed: clean" 0
try preview "left alone" 1
said="$(powershell -NoProfile -ExecutionPolicy Bypass -File "$(cygpath -w "$PS1")" -Name "$NAME")"; [[ $? == 0 && "$said" == "not running" ]] && echo "ok    none: $said" || { echo "FAIL  none: $said"; bad=1; }
rm -rf "$W"
[ "$bad" = 0 ] && echo "closetest: all passed" || { echo "closetest: FAILED"; exit 1; }
