cmake_minimum_required(VERSION 3.20)
project(visceral_re8 C CXX)

# Visceral RE8, rebuild 2 (2026-11-26): a REFramework plugin for praydog's nightly. VS2022 Build Tools.
# tools/build.sh builds it, checks the exports and the rule-set scans, and installs through tools/install.sh.
set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

add_library(visceral_re8 SHARED
    src/plugin.cpp
    src/base.cpp
    src/switches.cpp
    src/bridge.cpp
    src/ready.cpp
    src/menubutton.cpp
    src/gun.cpp
    src/leftgrip.cpp
    src/json_mini.cpp
    src/nodock.cpp
    src/jointwriter.cpp
    src/pool.cpp
    src/poolmake.cpp
    src/poolshow.cpp
    src/tablets.cpp
    src/options.cpp
    src/optionsfile.cpp
    src/things.cpp
    src/backspots.cpp
    src/heal.cpp
    src/medhand.cpp
    src/steadylight.cpp
    src/steadylight_file.cpp
    src/journal.cpp
    src/padpress.cpp
    src/cardnums.cpp
    src/armstretch.cpp
    src/bodyposer.cpp
    src/kick.cpp
    src/accuracy.cpp
    src/smoothgate.cpp
    src/steer.cpp
    src/haptics.cpp
    src/ammo.cpp
    src/reload.cpp
    src/reloadpose.cpp
    src/reloadhook.cpp
    src/rack.cpp
    src/boltright.cpp
    src/breech.cpp
    src/breechset.cpp
    src/gateload.cpp
    src/gunrounds.cpp
    src/magrounds.cpp
    src/eject.cpp
    src/gunsounds.cpp
    src/gunfoley.cpp
    src/dryclick.cpp
    src/floormag.cpp
    src/wall.cpp
    src/puppet.cpp
    src/partmove.cpp
    src/magtune.cpp
    src/approach.cpp
    src/zonenear.cpp
    src/fingerwall.cpp
    src/solids.cpp
    src/gunshapes.cpp
    src/shells.cpp
    src/trigger.cpp
    src/pullread.cpp
    src/bbutton.cpp
    src/fingers.cpp
    src/handpose.cpp
    src/fireclip.cpp
    src/gunpick.cpp
    src/spare.cpp
    src/handed.cpp
    src/sparefire.cpp
    src/holsters.cpp
    src/crosshide.cpp
    src/scopelens.cpp
    src/carryarms.cpp
    src/gamearms.cpp
    src/gate.cpp
    src/doors.cpp
    src/doorsounds.cpp
    src/leanrec.cpp
    src/leanfix.cpp
    src/rec.cpp
    src/bodyturn.cpp
    src/sleephands.cpp
    src/spinestill.cpp
    src/gamevalues.cpp
    src/gamebridge/bridge.c)   # 2026-12-11: the MCP Game Bridge (gamevalues.h)
target_include_directories(visceral_re8 PRIVATE include src)
set_source_files_properties(src/gamebridge/bridge.c PROPERTIES COMPILE_DEFINITIONS _CRT_SECURE_NO_WARNINGS)
target_link_libraries(visceral_re8 PRIVATE psapi)   # the game bridge's "modules" answer
set_target_properties(visceral_re8 PROPERTIES OUTPUT_NAME "visceral_re8" PREFIX "")
target_compile_definitions(visceral_re8 PRIVATE NOMINMAX WIN32_LEAN_AND_MEAN)
if(MSVC)
    target_compile_options(visceral_re8 PRIVATE /W4 /utf-8 /wd4267 /wd4189 /MP8)   # eight files at a time; two warnings inside praydog's API.hpp
    target_link_options(visceral_re8 PRIVATE "/Brepro")                        # same source, same hash
endif()

# the frame's maths against sums built another way (tools/build.sh --test); not part of the plugin
add_executable(mathtest EXCLUDE_FROM_ALL tests/mathtest.cpp src/base.cpp)
target_include_directories(mathtest PRIVATE include src)
target_compile_definitions(mathtest PRIVATE NOMINMAX WIN32_LEAN_AND_MEAN)
if(MSVC)
    target_compile_options(mathtest PRIVATE /utf-8 /wd4267 /wd4189)
endif()

# the hand wall's SHIPPED sums (src/wallmath.h) against cases worked out by hand, no game (2026-12-02)
add_executable(walltest EXCLUDE_FROM_ALL tests/walltest.cpp)
target_include_directories(walltest PRIVATE src)
if(MSVC)
    target_compile_options(walltest PRIVATE /utf-8 /W4)
endif()

# the stomach still, nothing above it moved (RE8-108): the shipped src/spinemath.h, no game
add_executable(spinetest EXCLUDE_FROM_ALL tests/spinetest.cpp)
target_include_directories(spinetest PRIVATE include src)
target_compile_definitions(spinetest PRIVATE NOMINMAX WIN32_LEAN_AND_MEAN)
if(MSVC)
    target_compile_options(spinetest PRIVATE /utf-8 /wd4267 /wd4189)
endif()

# fingers that give way sideways (RE8-170): the shipped src/spreadmath.h, two hands made of numbers, no game
add_executable(spreadtest EXCLUDE_FROM_ALL tests/spreadtest.cpp)
if(MSVC)
    target_compile_options(spreadtest PRIVATE /utf-8 /W4)
endif()

# the finger shapes' SHIPPED sums (src/fingermath.h) against cases worked out by hand, no game (2026-12-16, RE8-164)
add_executable(fingertest EXCLUDE_FROM_ALL tests/fingertest.cpp)
target_include_directories(fingertest PRIVATE src)
if(MSVC)
    target_compile_options(fingertest PRIVATE /utf-8 /W4)
endif()

# the SHIPPED rules of the guns that open to load (src/breechmath.h), played through with no game (2026-12-25, RE8-224)
add_executable(breechtest EXCLUDE_FROM_ALL tests/breechtest.cpp src/base.cpp)
target_include_directories(breechtest PRIVATE include src)
target_compile_definitions(breechtest PRIVATE NOMINMAX WIN32_LEAN_AND_MEAN)
if(MSVC)
    target_compile_options(breechtest PRIVATE /utf-8 /wd4267 /wd4189)
endif()

# the magazine's look (RE8-225): the shipped src/magroundsmath.h against the game's own rule, no game
add_executable(magroundstest EXCLUDE_FROM_ALL tests/magroundstest.cpp)
if(MSVC)
    target_compile_options(magroundstest PRIVATE /utf-8 /W4)
endif()

# the handling sounds (RE8-226): the shipped src/gunsoundsmath.h, no game
add_executable(gunsoundstest EXCLUDE_FROM_ALL tests/gunsoundstest.cpp)
if(MSVC)
    target_compile_options(gunsoundstest PRIVATE /utf-8 /W4)
endif()

# the ammo line of a weapon card (RE8-246): the shipped src/cardnumsmath.h, read back off the card, no game
add_executable(cardnumstest EXCLUDE_FROM_ALL tests/cardnumstest.cpp)
if(MSVC)
    target_compile_options(cardnumstest PRIVATE /utf-8 /W4)
endif()

# handgun accuracy from the hold and the speed (RE8-230): the shipped src/accuracymath.h, no game
add_executable(accuracytest EXCLUDE_FROM_ALL tests/accuracytest.cpp)
if(MSVC)
    target_compile_options(accuracytest PRIVATE /utf-8 /W4)
endif()

# the hand's swing for a thrown magazine (RE8-293): the shipped src/throwmath.h, no game
add_executable(magthrowtest EXCLUDE_FROM_ALL tests/magthrowtest.cpp)
if(MSVC)
    target_compile_options(magthrowtest PRIVATE /utf-8 /W4)
endif()

# two shells per pouch grab (RE8-296): the shipped src/shellrules.h, no game
add_executable(shellruletest EXCLUDE_FROM_ALL tests/shellruletest.cpp)
if(MSVC)
    target_compile_options(shellruletest PRIVATE /utf-8 /W4)
endif()

# which hand holds the gun and which works on it, and the mirror (RE8-273, RE8-274): the shipped src/sidestable.h, no game
add_executable(sidestest EXCLUDE_FROM_ALL tests/sidestest.cpp)
if(MSVC)
    target_compile_options(sidestest PRIVATE /utf-8 /W4)
endif()
# when a trigger pulled by an amount counts as pressed, and the headset library's shapes (RE8-210): the shipped src/pullmath.h and src/xrmini.h, no game
add_executable(pulltest EXCLUDE_FROM_ALL tests/pulltest.cpp)
file(GLOB PULLTEST_XR "$ENV{USERPROFILE}/github-backups/*/third_party/openxr/openxr.h")   # another project's copy of the standard's header, when it is on this PC
if(PULLTEST_XR)
    list(GET PULLTEST_XR 0 PULLTEST_XR)
    get_filename_component(PULLTEST_XR "${PULLTEST_XR}" DIRECTORY)
    get_filename_component(PULLTEST_XR "${PULLTEST_XR}" DIRECTORY)
    target_include_directories(pulltest PRIVATE "${PULLTEST_XR}")
    target_compile_definitions(pulltest PRIVATE PULLTEST_OPENXR)
endif()
if(MSVC)
    target_compile_options(pulltest PRIVATE /utf-8 /W4)
endif()
# which pistol lives in the spare holster (RE8-273): the shipped src/sparerule.h, no game
add_executable(sparetest EXCLUDE_FROM_ALL tests/sparetest.cpp)
if(MSVC)
    target_compile_options(sparetest PRIVATE /utf-8 /W4)
endif()

# when a pistol's two-handed grip may be taken (RE8-285, RE8-287): the shipped src/griprules.h, no game
add_executable(gripruletest EXCLUDE_FROM_ALL tests/gripruletest.cpp)
if(MSVC)
    target_compile_options(gripruletest PRIVATE /utf-8 /W4)
endif()

# a zone shaped with nodes and the grip animation zone (RE8-370, RE8-369): the shipped src/zoneshape.h and the lifted src/evp_half_shapes.h, no game
add_executable(zoneshapetest EXCLUDE_FROM_ALL tests/zoneshapetest.cpp src/json_mini.cpp)
target_compile_definitions(zoneshapetest PRIVATE NOMINMAX)
if(MSVC)
    target_compile_options(zoneshapetest PRIVATE /utf-8 /W4)
endif()

# what a press of the right grip in a holster means (RE8-270): the shipped src/holstermath.h and src/thingslist.h, no game
add_executable(holstertest EXCLUDE_FROM_ALL tests/holstertest.cpp)
if(MSVC)
    target_compile_options(holstertest PRIVATE /utf-8 /W4)
endif()

# the med bottle in the hand (F-728) and the M1897's hammer and carrier (F-725): the shipped src/medrules.h and src/pumpparts.h, no game
add_executable(medtest EXCLUDE_FROM_ALL tests/medtest.cpp)
if(MSVC)
    target_compile_options(medtest PRIVATE /utf-8 /W4)
endif()

# the automatic brightness held (RE8-236): the shipped src/steadylight_file.cpp, no game
add_executable(optionstest EXCLUDE_FROM_ALL tests/optionstest.cpp src/optionsfile.cpp src/steadylight_file.cpp)   # RE8-234: the VR options screen's table, sticks and files
target_compile_definitions(optionstest PRIVATE NOMINMAX WIN32_LEAN_AND_MEAN)
if(MSVC)
    target_compile_options(optionstest PRIVATE /utf-8 /W4)
endif()

add_executable(lighttest EXCLUDE_FROM_ALL tests/lighttest.cpp src/steadylight_file.cpp)
if(MSVC)
    target_compile_options(lighttest PRIVATE /utf-8 /W4)
endif()

# when the journal opens and turns to its files (RE8-270): the shipped src/journalstep.h, no game
add_executable(journaltest EXCLUDE_FROM_ALL tests/journaltest.cpp)
if(MSVC)
    target_compile_options(journaltest PRIVATE /utf-8 /W4)
endif()

# the SHIPPED rule of picking a weapon tablet (src/tabletmath.h), no game (2026-12-25, RE8-246)
add_executable(tablettest EXCLUDE_FROM_ALL tests/tablettest.cpp)
if(MSVC)
    target_compile_options(tablettest PRIVATE /utf-8 /W4)
endif()

# the lean fix's SHIPPED sums (src/leanmath.h) run over the recorded lean lines of a kept log, no game
add_executable(leanreplay EXCLUDE_FROM_ALL tests/leanreplay.cpp)
target_include_directories(leanreplay PRIVATE src)
if(MSVC)
    target_compile_options(leanreplay PRIVATE /utf-8 /W4)
endif()
