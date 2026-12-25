@echo off
rem Set VICEHOOK_SDK to the SDK folder from the ViceHook release first.
setlocal
cd /d "%~dp0"
if not exist "%VICEHOOK_SDK%\inc\main.h" (echo Set VICEHOOK_SDK to ViceHook's SDK folder first. & exit /b 1)
if not defined VCINSTALLDIR for /f "usebackq delims=" %%i in (`"%ProgramFiles(x86)%\Microsoft Visual Studio\Installer\vswhere.exe" -latest -products * -property installationPath`) do call "%%i\VC\Auxiliary\Build\vcvars64.bat" >nul
if not exist build mkdir build
cl /nologo /c /O2 /MT /Fobuild\ src\minhook\src\buffer.c src\minhook\src\hook.c src\minhook\src\trampoline.c src\minhook\src\hde\hde64.c
if errorlevel 1 exit /b 1
cl /nologo /LD /O2 /EHsc /std:c++17 /MT /I"%VICEHOOK_SDK%\inc" src\EngineDrivetrainSwaps.cpp build\buffer.obj build\hook.obj build\trampoline.obj build\hde64.obj /Fe:build\EngineDrivetrainSwaps.asi /Fo:build\EngineDrivetrainSwaps.obj /link "%VICEHOOK_SDK%\lib\ViceHook.lib" user32.lib
