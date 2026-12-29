@echo off
rem Finds the game in Steam by itself, or drag the game folder onto this file.
if "%~1"=="" (powershell -NoProfile -ExecutionPolicy Bypass -File "%~dp0install.ps1") else (powershell -NoProfile -ExecutionPolicy Bypass -File "%~dp0install.ps1" -Game "%~1")
pause
