@echo off
setlocal EnableExtensions
set "PROJECT=%~dp0.."
pushd "%PROJECT%" || exit /b 1
call build.bat || (popd & exit /b 1)
set "VSWHERE=%ProgramFiles(x86)%\Microsoft Visual Studio\Installer\vswhere.exe"
set "VSINSTALL="
for /f "usebackq delims=" %%I in (`"%VSWHERE%" -latest -products * -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath`) do set "VSINSTALL=%%I"
call "%VSINSTALL%\Common7\Tools\VsDevCmd.bat" -arch=amd64 -host_arch=amd64 >nul
cl /nologo /std:c++20 /MT /O2 /EHsc /utf-8 /W4 /I"third_party\spice-sdk\include" /I"src" /Fo:build\obj\ /Fe:"build\test_core.exe" tests\test_core.cpp src\ini_config.cpp src\sd9_gain.cpp
if errorlevel 1 (echo ERROR: test_core build failed & popd & exit /b 1)
cl /nologo /std:c++20 /MT /O2 /EHsc /utf-8 /W4 /I"third_party\spice-sdk\include" /Fo:build\obj\ /Fe:"build\smoke_host.exe" tests\smoke_host.cpp
if errorlevel 1 (echo ERROR: smoke_host build failed & popd & exit /b 1)
popd
exit /b 0
