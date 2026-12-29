@echo off
rem Finds the game in Steam by itself, or drag the game folder onto this file.
if "%~1"=="" (powershell -NoProfile -ExecutionPolicy Bypass -File "%~dp0install.ps1" -Uninstall) else (powershell -NoProfile -ExecutionPolicy Bypass -File "%~dp0install.ps1" -Uninstall -Game "%~1")
pause
