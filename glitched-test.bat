@echo off
rem Glitched test: starts a level with only what a glitched route needs, and marks it when you make it. No Archipelago server or client.
rem It has its own save folder (testgame\glitchuser), so your practice and Archipelago saves stay as they are.
cd /d "%~dp0testgame"
if not exist glitchuser mkdir glitchuser
if not exist glitchuser\cloud_profile.bin if exist playuser\cloud_profile.bin copy /y playuser\cloud_profile.bin glitchuser\ > nul
if exist "playuser\My Games" xcopy /e /i /y /q "playuser\My Games" "glitchuser\My Games" > nul
cd Binaries\Win32
set QCAP_TEST=
set QCAP_PRACTICE=1
set QCAP_GLITCH=1
set QCAP_PORT=38202
set SteamAppId=200010
set SteamGameId=200010
start "" powershell -NoProfile -WindowStyle Hidden -ExecutionPolicy Bypass -File "%~dp0prototype\glitched-panel.ps1"
start "" TryGame-Win32-Shipping.exe -seekfreeloadingpcconsole
