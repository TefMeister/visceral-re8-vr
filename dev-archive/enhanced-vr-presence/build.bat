@echo off
rem Builds Enhanced VR Presence into dist\ (C#, the compiler that ships with Windows' .NET Framework 4, as the poser family).
rem Then `dist\EnhancedVRPresence.exe --selftest build\selftest` checks the file rules without the game.
rem kit\Json.cs and kit\Skin.cs are COPIES of hand-poser-vr\kit (the family's look and its JSON reader); the one copy
rem lives there and is not edited here.
setlocal
set HERE=%~dp0
if not exist "%HERE%dist" mkdir "%HERE%dist"
if not exist "%HERE%build" mkdir "%HERE%build"
"%WINDIR%\Microsoft.NET\Framework64\v4.0.30319\csc.exe" /nologo /target:winexe /optimize+ /main:Program ^
   /out:"%HERE%dist\EnhancedVRPresence.exe" "%HERE%app\*.cs" "%HERE%kit\*.cs"
if errorlevel 1 (echo APP BUILD FAILED & exit /b 1)
echo BUILD OK: %HERE%dist
