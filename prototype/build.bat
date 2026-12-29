@echo off
call "C:\Program Files (x86)\Microsoft Visual Studio\2022\BuildTools\VC\Auxiliary\Build\vcvarsall.bat" x86 >nul
cd /d "%~dp0"
if not exist out mkdir out
cl /nologo /LD /MT /O2 /EHa /std:c++17 /W3 /D_CRT_SECURE_NO_WARNINGS /DNOMINMAX main.cpp reflect.cpp bridge.cpp steamguard.cpp /Foout\ /Feout\dinput8.dll
