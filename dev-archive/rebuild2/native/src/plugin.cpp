// plugin.cpp -- Visceral RE8, rebuild 2 (started 2026-11-26): the frame. It only wires things together.
//
// From zero (Tefa, 2026-11-25): the game is the stock game + praydog's REFramework nightly + his VR layer; the mod
// is built again piece by piece as he plays, each piece to the rule set of the design note
// (modding-notes/2026-11-25d-clean-rebuild-2-design.md, section 5). b178's source (dev-archive/native) is the
// reference that is read; nothing of it is copied in whole.
//
// The frame's parts and the rule each one carries:
//   base         logging, maths, the checked calls into the game                     rule 6
//   switches     off.txt: every part can be switched off without a rebuild           rule 10
//   bridge       praydog's flags and the VR state, in from Lua (one float array)     design item 3
//   ready        the player and the one "the hands are the player's" flag            rules 7, 9
//   gun          the gun in hand: its id, its kind, its slide and magazine joints     design item 4 (2026-12-01)
//   leftgrip     the left hand on the gun: the grip zones, the nearest part, the kept holds (2026-12-01)
//   nodock       praydog's own left-hand dock off while a gun is in hand (2026-12-01)   rule 8
//   jointwriter  the only code that writes a joint; once per joint, fixed order      rules 1, 2, 3
// Features on it:
//   fingers      an empty hand's fingers stay still (2026-11-26)
//   bodyturn     the body no longer turns as one chunk with the head; the walk follows the head (2026-11-26)
//   sleephands   a hand whose controller fell asleep stays where it was (2026-11-26)
//   spinestill   the stomach no longer turns with the head (2026-11-26; since 2026-12-31 without moving anything above it, RE8-108)
//   carryarms    the game's own arms held steady while Rose is carried (2026-11-26)
//   gamearms     decides "the game's own arms are showing" (Rose); the scene list (2026-11-26, was a script)
//   gate         THE REQUEST GATE: the only code that asks the game to start or switch something   rule 5
//   doors        a hand on a door opens it, never from afar; with Rose, walking in does (2026-11-26)
//   doorsounds   which of a door's ten sounds play; the first "partly open" one muted (2026-11-26)
//   leanfix      the body at a stop: measures the neck against the eyes as drawn; moves the body only when
//                bodyplace.json says "lean": 1 (2026-11-26, RE8-092)
//   rec          THE RECORDERS: Camera Jitter BeG0nE, Ghost Hand BeG0nE, the walk file (2026-11-26, RE8-091)
//   pool         THE OBJECT POOL: the only code that makes an object; made once, then only moved (2026-12-02)   rule 4
//   ammo         the rounds of the gun in hand, Village's own model (2026-12-02)
//   reload       the magazine by hand, two magazines; the pouch; the game's own reload skipped (2026-12-02)   rule 8
//   magrounds    the magazine out of the gun looks as full as its own rounds (2026-12-25, RE8-225)
//   wall         a hand stops at the other hand and at the other forearm; wallmath.h holds its sums (2026-12-02)
//   gunsonly     a quick slot holding the knife, a mine or a bomb counts as empty: the short grip is always a gun (2026-12-26, RE8-275)
//   swappress    with a spot's second thing in hand a short press swaps for the spot's gun, a long one puts it away (2026-12-26, RE8-270)
//   accuracy     a magazine handgun's accuracy from how it is held and how fast the player moves, Tefa's nine numbers (2026-12-26, RE8-230)
//   handsmooth   the gun hand smoothed against the hand's own shake, GUNS ONLY, never melee (2026-12-26, RE8-227; a pistol in two hands: a quarter, RE8-295)
//   ltrelease    a long gun's magazine is let go by the left trigger with the left hand on it; B only on pistols (2026-12-26, RE8-286)
//   magthrow     a magazine let go of leaves with the hand's swing and lands where it flies (2026-12-26, RE8-293); off = it falls straight
//   twoshells    a pouch grab takes two shells and both go in by themselves (2026-12-26, RE8-296); off = one a grab, as before
//   wallyield    ... and gives way beside a grip zone of the gun in hand (2026-12-26, F-691); off = it never gives way
//   heldplay     the app's fly keeps the head for the holster spots only once in play (2026-12-26, F-693); off = at once
//   gunsounds    each gun's own handling sounds: slide, pump, bolt, magazine, rounds (2026-12-25, RE8-226)
//   gunfoley     ... the game's own ones after a pump or bolt gun's shot go quiet                          rule 8
//   dryclick     ... the empty click
//   puppet       the left hand on a move's pose while the desktop app says so; the fly switch (2026-12-05, RE8-107)
//   fireclip     FIRE on the app's timeline: the next shot's clips held on the slider's frame (2026-12-09, RE8-110)
//   handpose     a hand at a spot on the gun takes Hand Poser's pose for it, eased (2026-12-09, RE8-107 2e)
//   fingerspread fingers touched from the side part, the neighbours go along (2026-12-31, RE8-170); a switch inside fingerwall
//   pullread     how far each trigger is pulled, from the headset itself; a pull counts as pressed from half way (2026-12-31, RE8-210)
//   gamevalues   THE MCP GAME BRIDGE: the tuning files' numbers by name, on a pipe; nothing on the frame (2026-12-11, DRK-039)
// Not built yet (each comes with the first feature that needs it): the arm-solver hook (rule 8), the performance
// recorder.
//
// WHERE THINGS RUN, and nowhere else:
//   UpdateBehavior, pre        read the bridge, refresh the player, the request gate, the parts' frame steps
//   PrepareRendering, post     parts ask for joints, then the joint writer writes them
//   LockScene, post            gamearms: the body's draw flag (after the loader's own hiding)
// Nothing of ours runs at BeginRendering (rule 1). Game functions hooked: bodyturn.cpp's (the body's direction),
// doors.cpp's (the walk-in open), doorsounds.cpp's two (the door's sound call), nodock.cpp's (praydog's dock) and
// reload.cpp's (the game's own reload request); all but the first only read a flag or their own argument and
// count (rule 8).
#include "accuracy.h"
#include "base.h"
#include "bodyturn.h"
#include "boltright.h"
#include "breech.h"
#include "approach.h"
#include "bridge.h"
#include "fingerwall.h"
#include "gunshapes.h"
#include "shells.h"
#include "trigger.h"
#include "carryarms.h"
#include "doors.h"
#include "doorsounds.h"
#include "eject.h"
#include "floormag.h"
#include "fingers.h"
#include "fireclip.h"
#include "gamearms.h"
#include "gamevalues.h"
#include "handpose.h"
#include "gun.h"
#include "gate.h"
#include "gateload.h"
#include "dryclick.h"
#include "gunfoley.h"
#include "gunrounds.h"
#include "gunsounds.h"
#include "jointwriter.h"
#include "leanfix.h"
#include "leftgrip.h"
#include "magrounds.h"
#include "nodock.h"
#include "partmove.h"
#include "armstretch.h"
#include "bbutton.h"
#include "bodyposer.h"
#include "kick.h"
#include "pool.h"
#include "pullread.h"
#include "poolshow.h"
#include "tablets.h"
#include "puppet.h"
#include "gunpick.h"
#include "backspots.h"
#include "heal.h"
#include "medhand.h"
#include "steadylight.h"
#include "holsters.h"
#include "padpress.h"
#include "crosshide.h"
#include "scopelens.h"
#include "reload.h"
#include "rack.h"
#include "leanrec.h"
#include "menubutton.h"
#include "options.h"
#include "ready.h"
#include "rec.h"
#include "sleephands.h"
#include "spinestill.h"
#include "sides.h"
#include "switches.h"
#include "handed.h"
#include "haptics.h"
#include "smoothgate.h"
#include "spare.h"
#include "sparefire.h"
#include "steer.h"
#include "solids.h"
#include "wall.h"

#include <windows.h>   // DllMain

using namespace vr8;

namespace {
constexpr const char* SERIES = "rebuild 2";

// off.txt's `frame` switches every part off, but not the two readers below and not the recorders: they change
// nothing in the game, and the bare base must be measurable (the legs' halving test, 2026-11-26).
void on_update() {
    switches::live();
    bridge::frame();
    ready::refresh();
    menubutton::frame();                           // 2026-12-25 (RE8-256): the menu press reaches the game with a pad connected too
    spare::frame();                                // 2026-12-30 (RE8-273): the spare handgun: which one it is, is it still in the left hand; before gun::refresh()
    gun::refresh();                                // a reader: the gun in hand (gun.h), for the recorders and the gun parts
    if (switches::off("frame")) { bridge::write(bridge::S_GAME_B, 0.0f); bridge::write(bridge::S_GUN_LEFT, 0.0f); padpress::let_go(); return; }
    handed::frame();                               // 2026-12-31 (RE8-274): the left-handed profile: does this gun's body hang on the left hand
    bbutton::frame();                              // 2026-12-22 (RE8-246 T1): B's tap and hold, before every part that reads them
    if (!switches::off("puppet")) puppet::frame();   // 2026-12-05: the app's file: puppet mode, the fly switch
    if (!switches::off("puppet")) gunpick::frame();  // 2026-12-17 (RE8-174): which known guns the case holds, once a second
    holsters::frame();                             // 2026-12-17 (RE8-160): the four holster spots, the right hand in / out
    backspots::frame();                            // 2026-12-25 (RE8-270): the med drink and the journal on the back; holsters says whose the right hand is
    heal::frame();                                 // ... was one drunk
    if (!switches::off("puppet") && !switches::off("fireclip")) fireclip::frame();   // 2026-12-09: FIRE held on a frame
    if (!switches::off("gamearms")) gamearms::frame();
    sparefire::frame();                            // 2026-12-30 (RE8-273): the left trigger fires the spare; before the gate: the shot is this frame's
    gate::run();                                   // what the parts asked for last frame is made here, only here
    padpress::frame();                             // 2026-12-25 (RE8-270): a button of the game's own pressed for the player, as the gate said
    tablets::frame();                              // 2026-12-22 (RE8-246): the weapon tablets: open on B held, where they stand
    options::frame();                              // 2026-12-29 (RE8-234): the VR options screen: Y in the pause menu
    if (!switches::off("pool")) poolshow::frame(); // ... and their pieces' making steps, show / hide (rule 4, as the pool's)
    if (!switches::off("pool")) pool::frame();     // 2026-12-02: THE OBJECT POOL's making steps and show / hide (rule 4)
    if (!switches::off("doorsounds")) doorsounds::frame();
    if (!switches::off("doors")) doors::frame();
    if (!switches::off("bodyturn")) bodyturn::frame();
    // 2026-12-01 (RE8-105 step 2): praydog's dock off while a gun is in hand, so the grip zones place the left hand
    if (!switches::off("nodock") && !switches::off("leftgrip")) { nodock::install(); nodock::frame(); }
    // 2026-12-02 (RE8-105 steps 3 and 4): the magazine by hand, two magazines (needs the left hand on the gun)
    if (!switches::off("reload") && !switches::off("leftgrip")) reload::frame();
    scopelens::frame();                            // 2026-12-29 (RE8-345): the rifle scope's camera keeps its own lens; asleep with no scope
    eject::frame();                                // 2026-12-22 (RE8-223): a pump / bolt gun's spent case waits for the hand
    if (!switches::off("reload") && !switches::off("leftgrip")) rack::frame();   // 2026-12-22 (RE8-223): an empty gun needs a rack after its magazine
    magrounds::frame();                            // 2026-12-25 (RE8-225): the magazine's look follows its rounds; after reload and rack: their word is this frame's
    accuracy::frame();                             // 2026-12-26 (RE8-230): a magazine handgun's bullets leave by the hold and the player's speed
    smoothgate::frame();                           // 2026-12-26 (RE8-227): how much the gun hand is smoothed: 0 with no gun in hand (never melee)
    if (!switches::off("shells") && !switches::off("leftgrip")) shells::frame();   // 2026-12-19 (RE8-207): shells into a pump shotgun by hand
    breech::frame();                               // 2026-12-25 (RE8-224): the guns that open to load; after rack (its word on firing stands for them)
    gateload::frame();                             // ... the Wolfsbane, loaded by the right hand
    medhand::frame();                              // 2026-12-29 (F-728): the med bottle in the hand; after gateload: it holds RT back too
    gunsounds::frame();                            // 2026-12-25 (RE8-226): the handling sounds; after every part that moves something on the gun
    gunfoley::frame();                             // ... the game's own ones quiet where the hand makes them now
    dryclick::frame();                             // ... the empty click; last: it reads this frame's word on firing
}

void measure() {                                   // after the joints are written: the body as it is drawn
    ready::render_tick();
    if (!switches::off("frame") && !switches::off("leanfix")) leanfix::pose();
    else bridge::write(bridge::S_LEAN, 0.0f);
    if (!switches::off("recorders")) rec::pose();
}

void on_prepare_rendering() {
    if (switches::off("frame")) { measure(); return; }
    spare::pose();         // 2026-12-30 (RE8-273): the spare on the left hand whatever the right hand's gun does to its joint; first: the kick and the hands read the gun
    handed::pose();        // 2026-12-31 (RE8-274): ... and the gun of a left-handed person
    sparefire::after();    // 2026-12-30: this frame's shot of the spare, before its kick
    if (!switches::off("crosshide")) { crosshide::install(); crosshide::pose(); }   // 2026-12-26 (RE8-220): the old four-name cross is out (the cards took its place); the game's own cross stays hidden
    steadylight::pose();   // 2026-12-29 (RE8-236): the automatic brightness held, after the game's late update; its own switch puts it back
    if (!switches::off("handpose")) handpose::pose();   // 2026-12-09: before fingers: a hand at a spot is this part's
    if (!switches::off("fingers")) fingers::pose();
    if (!switches::off("carryarms")) carryarms::pose();
    if (!switches::off("sleephands")) sleephands::pose();
    if (!switches::off("bodyturn")) spinestill::pose();   // it looks at its own switch: what is ours must be given back
    if (!switches::off("doors")) doors::pose();
    if (!switches::off("kick") && !switches::off("fireclip")) kick::pose();   // 2026-12-11 (RE8-133): before every hand part: they read the kicked gun hand
    const bool boltright_on = !switches::off("boltright") && !switches::off("partmove") && !switches::off("leftgrip");
    if (!boltright_on) bridge::write(bridge::S_BLOCK_AIM, 0.0f);
    if (boltright_on) boltright::carry();              // 2026-12-22 (RE8-223): the rifle carried by the left hand, BEFORE everything that reads the gun
    gateload::carry();                                 // 2026-12-25 (RE8-224): the Wolfsbane carried by the left hand, its cover and drum: after boltright's word on aiming
    if (!switches::off("partmove") && !switches::off("leftgrip")) partmove::pose();   // 2026-12-14 (RE8-140): the part's pull, before the hands read it
    breech::pose();                                    // 2026-12-25 (RE8-224): the open drum / barrel, before the hands read it
    if (boltright_on) boltright::hand();               // ... and the right hand on the bolt as far as it is pulled now
    if (holsters::aim_back() || gun::now().spare) bridge::write(bridge::S_BLOCK_AIM, 1.0f);   // (RE8-273: with the spare out and the right hand empty RG works on the spare)
    // 2026-12-25 (RE8-260): a holster's grip press is no aim; after boltright's word
    if (!switches::off("puppet")) puppet::pose();       // 2026-12-05: before the hand parts: the app's hand, if any
    if (!switches::off("leftgrip")) leftgrip::pose();   // 2026-12-01 (RE8-105 step 2): the left hand on the gun
    steer::pose();                                     // 2026-12-27 (RE8-346): the left hand steers a long gun held at its front: the word for the script
    if (!switches::off("reload") && !switches::off("leftgrip")) reload::pose();   // 2026-12-02: the magazine, the spare
    if (!switches::off("leftgrip")) { holsters::pose(); backspots::pose(); }   // 2026-12-17 (RE8-160): the open holster row's sphere, before the pool places it
    if (!switches::off("approach") && !switches::off("leftgrip")) approach::pose();   // 2026-12-16 (RE8-153): a free hand in a zone, shifted by how deep it is; BEFORE the wall reads the hand
    if (!switches::off("haptics")) haptics::pose();     // 2026-12-22 (RE8-221): the left-on-gun flag and the rumble strength, for the script
    if (!switches::off("solids")) solids::place();      // 2026-12-22 (RE8-219 F / RE8-238): the body's and the world's shapes, before the hands are pushed
    if (!switches::off("wall")) wall::pose();           // 2026-12-02 (RE8-104): a hand stops at the other hand and forearm
    if (!switches::off("shells") && !switches::off("leftgrip")) shells::pose();   // 2026-12-19 (RE8-207): the shell in the hand / sliding in, before the pool places it
    breech::hands();                                   // 2026-12-25 (RE8-224): a round or a case in the left hand ...
    gateload::hands();                                 // ... or the right one
    gunrounds::pose();                                 // ... and the gun's own rounds drawn there, after both have asked
    medhand::pose();                                   // 2026-12-29 (F-728): the med bottle's turn in the hand
    floormag::pose();                                  // 2026-12-22 (RE8-222): the magazines lying on the floor, before the pool places them
    if (!switches::off("pool")) { tablets::pose(); options::pose(); poolshow::pose(); }   // 2026-12-22 (RE8-246): the tablets where they stand
    if (!switches::off("pool")) pool::pose();           // 2026-12-02: the pool's objects, where they were asked to be
    if (!switches::off("bodyposer")) bodyposer::pose();     // 2026-12-11 (RE8-112): the body's own sizes, before the rubber arms read them
    if (!switches::off("armstretch")) armstretch::pose();   // 2026-12-06: last: the rubber arms, from every target asked
    if (!switches::off("leanrec")) leanrec::pose();   // dev only: measures, changes nothing
    if (!switches::off("trigger")) trigger::pose();     // 2026-12-19 (RE8-209): the trigger pull: the gun's Trigger joint, the index's curl (fingerwall adds it)
    if (!switches::off("fingerwall")) fingerwall::pose();   // 2026-12-16 (RE8-164 stage 3): last frame's finger bends, as extra turns
    jointwriter::flush();
    if (!switches::off("bodyposer")) bodyposer::after_flush();   // the hands against their targets, with the lengths in
    if (!switches::off("wall")) wall::after_flush();    // the drawn wrists against where the wall's sums put them
    if (!switches::off("gunshapes")) gunshapes::place();           // 2026-12-19 (RE8-198 / RE8-199): the gun's shapes placed first: the left fingers meet them
    if (!switches::off("fingerwall")) fingerwall::after_flush();   // 2026-12-16 (RE8-164 stage 1): the finger shapes measured, before the state file
    if (!switches::off("gunshapes")) gunshapes::after_flush();     // 2026-12-19 (RE8-198): the gun's own shapes placed, drawn, measured to the fingers
    if (!switches::off("pool")) pool::pose_late();     // 2026-12-20 (F-488 / RE8-212): the shapes asked above placed on THIS frame, not the next
    if (!switches::off("gunshapes") && !switches::off("pool")) gunshapes::check_same_frame();   // ... and read back: the proof
    if (!switches::off("puppet")) puppet::after_flush();   // the state file for the app
    measure();
}

void on_lock_scene() {
    if (switches::off("frame") || switches::off("gamearms")) return;
    gamearms::lock_scene();
}
} // namespace

extern "C" __declspec(dllexport) void reframework_plugin_required_version(REFrameworkPluginVersion* version) {
    version->major = REFRAMEWORK_PLUGIN_VERSION_MAJOR;
    version->minor = REFRAMEWORK_PLUGIN_VERSION_MINOR;
    version->patch = REFRAMEWORK_PLUGIN_VERSION_PATCH;
}

extern "C" __declspec(dllexport) bool reframework_plugin_initialize(const REFrameworkPluginInitializeParam* param) {
    g_param = param;
    try {
        API::initialize(param);
    } catch (...) {
        param->functions->log_error("%s API init failed, nothing will run", TAG);
        return true;
    }
    LOGI("%s loaded: %s, the frame + still fingers + carry arms + body turn + sleeping hands + still spine + game arms + doors by hand + the recorders + the lean fix (measuring)", TAG, SERIES);
    pullread::install();         // 2026-12-31 (RE8-210): how far each trigger is pulled; its work was done in DllMain below, this says so
    gamevalues::start(SERIES);   // 2026-12-11 (DRK-039): the MCP Game Bridge: the tuning files' numbers by name
    param->functions->on_pre_application_entry("UpdateBehavior", []() { on_update(); });
    param->functions->on_post_application_entry("UpdateHID", []() { menubutton::hid(); });   // 2026-12-25 (RE8-256): the press is there only now
    param->functions->on_post_application_entry("PrepareRendering", []() { on_prepare_rendering(); });
    param->functions->on_post_application_entry("LockScene", []() { on_lock_scene(); });
    return true;
}

// 2026-12-31 (RE8-210): the one thing that cannot wait for the start above: praydog's layer names its controls to the headset once, and
// that is sometimes over before our start. No file, no log, no game call here (Windows holds its loader lock)
BOOL WINAPI DllMain(HINSTANCE, DWORD why, LPVOID) {
    if (why == DLL_PROCESS_ATTACH) vr8::pullread::early();
    return TRUE;
}
