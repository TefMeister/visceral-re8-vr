@echo off
rem evp_start.bat -- ONE double click (Tefa, 2026-12-06: "how do i start the game with the robot myself?"): Village on the
rem OpenXR Simulator with the robot holding the LEMI, still and close, the view level, and Enhanced VR Presence open.
rem   1. the robot's hands (puppet.py run) in a small window of its own, minimised: closing that window stops the hands
rem   2. Village on the pretend headset; since 2026-12-13 Tefa drives the menus himself (robot_boot_slot.sh you)
rem   3. the head level (the gun then sits in front of the view); the app is Tefa's to open (2026-12-13)
rem Refuses when Village is already running (a second copy would start on top).
setlocal
set SIM=%~dp0
tasklist /FI "IMAGENAME eq re8.exe" | "%SystemRoot%\System32\find.exe" /I "re8.exe" >nul && (echo Village is already running: close it first. & pause & exit /b 1)
rem 2026-12-13 (Tefa): YOU drive the menus with the keyboard; the robot's hands start only once a gun is in hand
rem (while they run the game listens to the pretend controllers and the keyboard barely answers).
python "%SIM%puppet.py" hold village >nul
echo Starting Village on the pretend headset. Drive the menus yourself into play (Load Game, your save).
echo The robot's hands and the app come on by themselves once a gun is in hand.
"%ProgramFiles%\Git\bin\bash.exe" "%SIM%robot_boot_slot.sh" you
rem 2026-12-21: only exit 3 means "in play, no gun yet"; 2 and 4 are refusals (the game never started), said once below
set RC=%errorlevel%
if "%RC%"=="3" (echo No gun in hand after 10 minutes: press a key here once you are in play. & pause)
rem 2026-12-16: the start stopped before the game (VR Bench did not switch on): nothing more to do
tasklist /FI "IMAGENAME eq re8.exe" | "%SystemRoot%\System32\find.exe" /I "re8.exe" >nul || (echo The game was not started: read the lines above. & pause & exit /b 1)
echo Starting the robot's hands...
start "Robot hands (close to stop them)" /min python "%SIM%puppet.py" run
"%SystemRoot%\System32\timeout.exe" /t 2 /nobreak >nul
python -c "import sys; sys.path.insert(0, r'%SIM%'); import evp; evp.head([0, 1.7, 0, 0, 0])"
rem 2026-12-13 (Tefa: "the only thing i really do need is the weapon held out in front of me and not completely
rem stretched out and that is all, everything else i want to control myself"): the app is no longer opened for him.
echo Done: the robot holds the gun in front of you. Open Enhanced VR Presence yourself when you want it.
"%SystemRoot%\System32\timeout.exe" /t 8 >nul
