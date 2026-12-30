@echo off
setlocal
cd /d "%~dp0"
if not exist build mkdir build
set "FLAGS=/nologo /O2 /MT /std:c++17 /EHsc /W3 /D_CRT_SECURE_NO_WARNINGS"
cl %FLAGS% tests\gear.cpp /Fobuild\test.obj /Febuild\gear-test.exe
if errorlevel 1 exit /b 1
if not errorlevel 0 exit /b 1
build\gear-test.exe
if errorlevel 1 exit /b 1
if not errorlevel 0 exit /b 1
for %%t in (bridge restore notices contexts) do (
    cl %FLAGS% tests\%%t.cpp /Fobuild\%%t.obj /Febuild\%%t.exe user32.lib winmm.lib
    if errorlevel 1 exit /b 1
    if not errorlevel 0 exit /b 1
    build\%%t.exe
    if errorlevel 1 exit /b 1
    if not errorlevel 0 exit /b 1
)
cl %FLAGS% /GL /Gy /Gw /LD src\SprintJumpMantle.cpp /Fobuild\SprintJumpMantle.obj user32.lib winmm.lib /link /LTCG /OPT:REF /OPT:ICF /implib:build\SprintJumpMantle.lib /out:build\SprintJumpMantle.asi
if errorlevel 1 exit /b 1
if not errorlevel 0 exit /b 1
dumpbin /exports /dependents build\SprintJumpMantle.asi
