@echo off
setlocal
cd /d "%~dp0"
if not defined VSCMD_VER call "%ProgramFiles(x86)%\Microsoft Visual Studio\18\BuildTools\VC\Auxiliary\Build\vcvars64.bat"
if errorlevel 1 exit /b 1
if not exist ..\build mkdir ..\build
cl /nologo /utf-8 /std:c++20 /O2 /EHsc /MT /W4 ApplyUpdate.cpp /Fo:..\build\ApplyUpdate.obj /Fe:..\build\ApplyUpdate.exe /link /SUBSYSTEM:WINDOWS
if errorlevel 1 exit /b 1
rc /nologo /fo ..\build\Version.res Version.rc
if errorlevel 1 exit /b 1
cl /nologo /utf-8 /std:c++20 /O2 /EHsc /MT /W4 /LD GTAVIPresence.cpp ..\build\Version.res /Fo:..\build\GTAVIPresence.obj /Fe:..\GTAVIPresence.asi
if errorlevel 1 exit /b 1
cl /nologo /utf-8 /std:c++20 /O2 /EHsc /MT /W4 Tests.cpp /Fo:..\build\Tests.obj /Fe:..\build\Tests.exe
if errorlevel 1 exit /b 1
..\build\Tests.exe
if errorlevel 1 exit /b 1


