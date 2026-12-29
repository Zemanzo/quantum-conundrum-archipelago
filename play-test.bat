@echo off
rem Starts the separate test copy of Quantum Conundrum with the prototype mod. Your own install, save and settings are not used.
cd /d "%~dp0testgame\Binaries\Win32"
set QCAP_TEST=
set SteamAppId=200010
set SteamGameId=200010
start "" TryGame-Win32-Shipping.exe -seekfreeloadingpcconsole
