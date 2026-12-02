@echo off
cd /d "%~dp0"
set SDL_VIDEODRIVER=windib
frankenforce.exe %*
