@echo off
rem Practice mode: the test copy of the game with every level open and a panel to switch the locks. No Archipelago server or client.
rem It has its own save folder (testgame\practiceuser), so your Archipelago runs stay as they are.
cd /d "%~dp0testgame"
if not exist practiceuser mkdir practiceuser
if not exist practiceuser\cloud_profile.bin if exist playuser\cloud_profile.bin copy /y playuser\cloud_profile.bin practiceuser\ > nul
if exist "playuser\My Games" xcopy /e /i /y /q "playuser\My Games" "practiceuser\My Games" > nul
cd Binaries\Win32
set QCAP_TEST=
set QCAP_PRACTICE=1
set QCAP_PORT=38202
set SteamAppId=200010
set SteamGameId=200010
start "" powershell -NoProfile -WindowStyle Hidden -ExecutionPolicy Bypass -File "%~dp0prototype\practice-panel.ps1"
start "" TryGame-Win32-Shipping.exe -seekfreeloadingpcconsole
