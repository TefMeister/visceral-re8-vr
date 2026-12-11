@echo off
rem evp_start.bat -- ONE double click (Tefa, 2026-12-06: "how do i start the game with the robot myself?"): Village on the
rem OpenXR Simulator with the robot holding the LEMI, still and close, the view level, and Enhanced VR Presence open.
rem   1. the robot's hands (puppet.py run) in a small window of its own, minimised: closing that window stops the hands
rem   2. Village, the Load Game list's slot 1 ("Village - Church", the LEMI in hand): robot_boot_slot.sh, about 2 minutes
rem   3. the head level, then the app
rem Refuses when Village is already running (a second copy would start on top).
setlocal
set SIM=%~dp0
tasklist /FI "IMAGENAME eq re8.exe" | "%SystemRoot%\System32\find.exe" /I "re8.exe" >nul && (echo Village is already running: close it first. & pause & exit /b 1)
echo Starting the robot's hands...
python "%SIM%puppet.py" hold village >nul
start "Robot hands (close to stop them)" /min python "%SIM%puppet.py" run
"%SystemRoot%\System32\timeout.exe" /t 2 /nobreak >nul
echo Starting Village with the robot: about 2 minutes. Do not click into the game window while it loads...
"%ProgramFiles%\Git\bin\bash.exe" "%SIM%robot_boot_slot.sh" 1
python -c "import sys; sys.path.insert(0, r'%SIM%'); import evp; evp.head([0, 1.7, 0, 0, 0])"
start "" "%USERPROFILE%\github-backups\enhanced-vr-presence\dist\EnhancedVRPresence.exe"
echo Done: press "Game left, app right" in Enhanced VR Presence.
"%SystemRoot%\System32\timeout.exe" /t 8 >nul
