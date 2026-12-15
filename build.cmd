@echo off
setlocal
cd /d "%~dp0"
if not exist release mkdir release
rc /nologo /fo release\icon.res src\icon.rc || exit /b 1
cl /nologo /utf-8 /std:c11 /O2 /MT /D_CRT_SECURE_NO_WARNINGS src\main.c /Fe:release\SF6Lite-v0.5.1-preview.exe /link /SUBSYSTEM:WINDOWS release\icon.res user32.lib gdi32.lib msimg32.lib ole32.lib shell32.lib
exit /b %errorlevel%
