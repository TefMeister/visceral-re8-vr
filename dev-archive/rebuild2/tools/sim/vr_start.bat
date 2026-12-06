@echo off
rem vr_start.bat -- ONE double click for Village in the REAL headset (Tefa, 2026-12-06: "if i want to start the game in vr, then
rem what do i do?"). The robot's start (evp_start.bat) switches VR Bench on for re8.exe and leaves the robot's hands running;
rem either would put the robot into a real VR run. So: the robot's hands stopped, VR Bench switched off for the game, then
rem Village started from Steam as usual (Virtual Desktop connected first: the game takes the headset from it).
rem Refuses when Village is already running.
setlocal
set SIM=%~dp0
tasklist /FI "IMAGENAME eq re8.exe" | "%SystemRoot%\System32\find.exe" /I "re8.exe" >nul && (echo Village is already running: close it first. & pause & exit /b 1)
echo Switching the robot off...
python "%SIM%puppet.py" stop >nul 2>&1
python "%USERPROFILE%\github-backups\_lanes-next-wt\plugins\lanes\tools\vrbench\vrbench.py" stop
echo Starting Village from Steam (have Virtual Desktop connected)...
start "" "steam://rungameid/1196590"
timeout /t 5 >nul
