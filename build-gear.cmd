@echo off
setlocal
cd /d "%~dp0"
set "SDK=%~1"
if not defined SDK set "SDK=%VICEHOOK_SDK%"
if not exist "%SDK%\inc\nativecaller.h" goto usage
if not exist "%SDK%\lib\ViceHook.lib" goto usage
if not exist build mkdir build
if errorlevel 1 exit /b 1
set "FLAGS=/nologo /EHsc /std:c++17 /O2 /MT /W4 /D_CRT_SECURE_NO_WARNINGS"
cl %FLAGS% /I"%SDK%\inc" tests\gear.cpp /Fobuild\gear-test.obj /Febuild\gear-test.exe
if errorlevel 1 exit /b 1
build\gear-test.exe
if errorlevel 1 exit /b 1
cl %FLAGS% /I"%SDK%\inc" /LD src\GearLight.cpp /Fobuild\GearLight.obj "%SDK%\lib\ViceHook.lib" user32.lib /link /out:build\GearLight.asi
exit /b %errorlevel%
:usage
echo Pass the ViceHook SDK directory or set VICEHOOK_SDK.
exit /b 1
