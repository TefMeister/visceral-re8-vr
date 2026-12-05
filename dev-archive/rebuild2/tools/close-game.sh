#!/usr/bin/env bash
# close-game.sh -- rebuild 2 (2026-12-05): close Village by its own window close, the way that WORKS on this PC.
# close-game.ps1 beside it cannot be run as a plain file here (PowerShell refuses script files), so this starts it with
# the bypass switch for that one file. Exit 0 = closed (or was not running), 1 = still there: do NOT start the game then.
# (2026-12-05: the plain call failed unseen, the install refused, and the next launch put a second copy on top.)
HERE="$(cd "$(dirname "$0")" && pwd)"
powershell -NoProfile -ExecutionPolicy Bypass -File "$(cygpath -w "$HERE/close-game.ps1")"
