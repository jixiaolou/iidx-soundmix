@echo off
setlocal EnableExtensions
rem Standalone build: uses only files inside this repository.
set "PROJECT=%~dp0"
pushd "%PROJECT%" || exit /b 1

set "VSWHERE=%ProgramFiles(x86)%\Microsoft Visual Studio\Installer\vswhere.exe"
if not exist "%VSWHERE%" (echo ERROR: vswhere.exe not found & popd & exit /b 1)
set "VSINSTALL="
for /f "usebackq delims=" %%I in (`"%VSWHERE%" -latest -products * -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath`) do set "VSINSTALL=%%I"
if not defined VSINSTALL (echo ERROR: Visual Studio C++ Build Tools not found & popd & exit /b 1)
call "%VSINSTALL%\Common7\Tools\VsDevCmd.bat" -arch=amd64 -host_arch=amd64 >nul
if errorlevel 1 (echo ERROR: VsDevCmd failed & popd & exit /b 1)

if not exist "build\obj" mkdir "build\obj"
cl /nologo /std:c++20 /MT /O2 /EHsc /utf-8 /LD /W4 /I"third_party\spice-sdk\include" /Fo:build\obj\ /Fe:"build\iidx-soundmix.dll" src\ini_config.cpp src\sd9_gain.cpp src\plugin.cpp src\iidx_soundmix.cpp /link /SUBSYSTEM:WINDOWS /MACHINE:X64 /DEBUG:NONE
if errorlevel 1 (echo ERROR: compile or link failed & popd & exit /b 1)
echo Built %PROJECT%build\iidx-soundmix.dll
echo This script does not copy files into a game installation.
popd
exit /b 0
