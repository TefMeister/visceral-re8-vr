@echo off
rem RE8-360: after painting on the pictures in options_skin: makes the game's files from them and puts them into Village (closed). See options_pictures.py
cd /d "%~dp0"
python options_pictures.py install
echo.
pause
