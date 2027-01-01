#!/usr/bin/env bash
# build.sh -- rebuild 2: build visceral_re8.dll (Release x64), run the rule-set scans, check the exports.
#   bash dev-archive/rebuild2/tools/build.sh             build + scans
#   bash dev-archive/rebuild2/tools/build.sh --install   ... then tools/install.sh (refuses while the game runs)
# The scans (design 2026-11-25d section 5) FAIL the build:
#   rule 1   no source file names BeginRendering as a callback (comments may say why not)
#   rule 2/3 no source file but jointwriter.cpp names a via.Joint setter
#   size     no hand-written source file over 800 lines
set -euo pipefail
HERE="$(cd "$(dirname "$0")/.." && pwd)"
SRC="$HERE/native/src"
BUILD="$HERE/native/build"
DLL="$BUILD/Release/visceral_re8.dll"

fail=0
# a callback is registered with the entry's name as a string literal: "BeginRendering"
if grep -n '"BeginRendering"' "$SRC"/*.cpp "$SRC"/*.h; then echo "SCAN FAILED (rule 1): BeginRendering used as a callback"; fail=1; fi
if grep -n '"set_LocalRotation"\|"set_LocalPosition"\|"set_Rotation"\|"set_Position"\|"set_LocalScale"' "$SRC"/*.cpp "$SRC"/*.h | grep -v "jointwriter.cpp"; then
    echo "SCAN FAILED (rules 2-3): a joint or transform setter outside jointwriter.cpp"; fail=1
fi
for f in "$SRC"/*.cpp "$SRC"/*.h; do
    n=$(wc -l < "$f"); [ "$n" -le 800 ] || { echo "SCAN FAILED (size): $(basename "$f") has $n lines"; fail=1; }
done
if grep -n '"BeginRendering"' "$HERE"/lua/visceral_re8_*.lua; then echo "SCAN FAILED (rule 11): one of our scripts hooks BeginRendering"; fail=1; fi
# RE8-234: the options screen's pictures are baked from its table: a row added without them would show another row's words
python "$HERE/tools/art/options_pictures.py" check || fail=1
[ "$fail" = 0 ] || exit 1
echo "scans: clean"

[ -f "$BUILD/CMakeCache.txt" ] || cmake -S "$HERE/native" -B "$BUILD" -G "Visual Studio 17 2022" -A x64 >/dev/null
# 2026-12-29: an anonymous namespace in a header gives every file its own copy of what it declares (reloadparts.h: the magazine stayed drawn on the gun)
if grep -lE "^[[:space:]]*namespace[[:space:]]*\{" "$HERE"/native/src/*.h; then echo "HEADER WITH AN ANONYMOUS NAMESPACE (above): give it a name"; exit 1; fi
rm -f "$DLL" "$BUILD"/Release/{spinetest,spreadtest,pulltest,sidestest,sparetest,mathtest,optionstest,lighttest,medtest,journaltest,holstertest,cardnumstest,gunsoundstest,magroundstest,walltest,fingertest,breechtest,tablettest,gripruletest,shellruletest,magthrowtest,accuracytest,zoneshapetest}.exe   # a failed build must never leave an old DLL (or an old test) behind
cmake --build "$BUILD" --config Release --parallel 4 --target visceral_re8 spinetest spreadtest pulltest sidestest sparetest mathtest optionstest lighttest medtest journaltest holstertest cardnumstest gunsoundstest magroundstest walltest fingertest breechtest tablettest gripruletest shellruletest magthrowtest accuracytest zoneshapetest --parallel 4 2>&1 | tee "$BUILD/last-build.log" | grep -E "warning|error|FAILED" || true
[ -f "$DLL" ] || { echo "BUILD FAILED"; exit 1; }
ls -l "$DLL"; sha256sum "$DLL"
for e in reframework_plugin_required_version reframework_plugin_initialize; do
    grep -q "$e" "$DLL" && echo "export $e: present" || { echo "export $e: MISSING"; exit 1; }
done
# 2026-12-30: the no-game tests run side by side (one after the other they took three seconds); every one's words are printed, every one that fails fails the build
OUT="$(mktemp -d)"; NAMES=(); WORDS=(); PIDS=()
check() { "$BUILD/Release/$1.exe" > "$OUT/$1.txt" 2>&1 & PIDS+=($!); NAMES+=("$1"); WORDS+=("$2"); }
# the maths check: the shipped base.cpp against sums built another way (native/tests/mathtest.cpp)
check mathtest "MATHS CHECK FAILED"
# the hand wall's sums (RE8-104): the shipped src/wallmath.h against cases worked out by hand (native/tests/walltest.cpp)
check walltest "WALL TEST FAILED"
# the finger shapes' sums (RE8-164): the shipped src/fingermath.h against cases worked out by hand (native/tests/fingertest.cpp)
check fingertest "FINGER TEST FAILED"
# fingers that give way sideways (RE8-170): the shipped src/spreadmath.h, no game
check spreadtest "SPREAD TEST FAILED"
# the stomach still, nothing above it moved (RE8-108): the shipped src/spinemath.h, no game
check spinetest "SPINE TEST FAILED"
# the guns that open to load (RE8-224): the shipped src/breechmath.h, every rule played through (native/tests/breechtest.cpp)
check breechtest "BREECH TEST FAILED"
# the magazine's look (RE8-225): the shipped src/magroundsmath.h against the game's own rule, no game
check magroundstest "magroundstest FAILED"
# the handling sounds (RE8-226): the shipped src/gunsoundsmath.h, no game
check gunsoundstest "gunsoundstest FAILED"
# the ammo line of a weapon card (RE8-246): the shipped src/cardnumsmath.h, read back off the card, no game
check cardnumstest "cardnumstest FAILED"
# what a press of the right grip in a holster means (RE8-270): the shipped src/holstermath.h and src/thingslist.h, no game
check holstertest "holstertest FAILED"
# the med bottle in the hand (F-728), the M1897's hammer and carrier (F-725): the shipped src/medrules.h and src/pumpparts.h, no game
check optionstest "OPTIONS TEST FAILED"   # RE8-234: the VR options screen's table, sticks and files
check lighttest "STEADY LIGHT TEST FAILED"   # RE8-236
check medtest "MED / PUMP PARTS TEST FAILED"
# when the journal opens and turns to its files (RE8-270): the shipped src/journalstep.h, no game
check journaltest "journaltest FAILED"
# when a pistol's two-handed grip may be taken (RE8-285, RE8-287): the shipped src/griprules.h, no game
check gripruletest "GRIP RULE TEST FAILED"
# zones shaped with nodes, the grip animation zone (RE8-370, RE8-369): the shipped src/zoneshape.h and the lifted shape maths, no game
check zoneshapetest "ZONE SHAPE TEST FAILED"
# which hand holds the gun, which works on it, and the mirror (RE8-273, RE8-274): the shipped src/sidestable.h, no game
check sidestest "SIDES TEST FAILED"
# when a trigger pulled by an amount counts as pressed (RE8-210): the shipped src/pullmath.h, and src/xrmini.h against the real openxr.h, no game
check pulltest "PULL TEST FAILED"
# which pistol lives in the spare holster (RE8-273): the shipped src/sparerule.h, no game
check sparetest "SPARE TEST FAILED"
# two shells per pouch grab (RE8-296): the shipped src/shellrules.h, no game
check shellruletest "SHELL RULE TEST FAILED"
# the hand's swing for a thrown magazine (RE8-293): the shipped src/throwmath.h, no game
check magthrowtest "MAG THROW TEST FAILED"
# handgun accuracy from the hold and the speed (RE8-230): the shipped src/accuracymath.h, no game
check accuracytest "ACCURACY TEST FAILED"
# picking a weapon tablet (RE8-246): the shipped src/tabletmath.h (native/tests/tablettest.cpp)
check tablettest "TABLET TEST FAILED"
bad=0
for i in "${!PIDS[@]}"; do
    r=0; wait "${PIDS[$i]}" || r=$?
    cat "$OUT/${NAMES[$i]}.txt"
    [ "$r" = 0 ] || { echo "${WORDS[$i]} (${NAMES[$i]}, exit $r)"; bad=1; }
done
rm -rf "$OUT"
[ "$bad" = 0 ] || exit 1
echo "no-game tests: ${#PIDS[@]} run, all passed"
# the event ease (RE8-098): the shipped lua/visceral_re8_ease.lua against the recorded slide, when a Lua is on this PC
if command -v lua >/dev/null 2>&1; then lua "$HERE/tools/easetest.lua" | tail -1 || { echo "EASE TEST FAILED"; exit 1; }; else echo "ease test: skipped, no lua on this PC"; fi
# hand smoothing, guns only (RE8-227): the shipped lua/visceral_re8_smooth.lua's sums, no game
if command -v lua >/dev/null 2>&1; then lua "$HERE/tools/smoothtest.lua" || { echo "SMOOTH TEST FAILED"; exit 1; }; else echo "smooth test: skipped, no lua on this PC"; fi
# the left hand steers a long gun (RE8-346): the shipped lua/visceral_re8_steer.lua's sums, no game
if command -v lua >/dev/null 2>&1; then lua "$HERE/tools/steertest.lua" || { echo "STEER TEST FAILED"; exit 1; }; else echo "steer test: skipped, no lua on this PC"; fi
# who throws a bomb (RE8-262): the shipped lua/visceral_re8_throw.lua
if command -v lua >/dev/null 2>&1; then lua "$HERE/tools/throwtest.lua" || { echo "THROW TEST FAILED"; exit 1; }; else echo "throw test: skipped, no lua on this PC"; fi
[ "${1:-}" = "--install" ] || exit 0
bash "$HERE/tools/install.sh"
