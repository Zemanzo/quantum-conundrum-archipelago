@echo off
call "C:\Program Files (x86)\Microsoft Visual Studio\2022\BuildTools\VC\Auxiliary\Build\vcvarsall.bat" x86 >nul
cd /d "%~dp0"
if not exist out mkdir out
echo DEATHLINES RCDATA "death-lines.txt"> out\deaths.rc
rc /nologo /i . /fo out\deaths.res out\deaths.rc
cl /nologo /LD /MT /O2 /EHa /std:c++17 /W3 /D_CRT_SECURE_NO_WARNINGS /DNOMINMAX main.cpp reflect.cpp bridge.cpp steamguard.cpp out\deaths.res /Foout\ /Feout\dinput8.dll
