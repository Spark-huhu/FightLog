@echo off
setlocal
cd /d "%~dp0"
if not exist release mkdir release
cl /nologo /utf-8 /std:c11 /O2 /MT /D_CRT_SECURE_NO_WARNINGS src\main.c /Fe:release\SF6Lite-v0.4.0.exe /link user32.lib ole32.lib shell32.lib
exit /b %errorlevel%
