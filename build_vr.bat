@echo off
rem Configures and builds the Skyrim VR plugin. Needs VS 2022 (C++), CMake, Ninja and VCPKG_ROOT.
setlocal
set "PATH=%PATH%;%ProgramFiles(x86)%\Microsoft Visual Studio\Installer"
for /f "delims=" %%i in ('vswhere.exe -version "[17,18)" -property installationPath') do set "VS=%%i"
if not defined VS (echo Visual Studio 2022 not found & exit /b 1)
set "KEEP_VCPKG=%VCPKG_ROOT%"
call "%VS%\VC\Auxiliary\Build\vcvars64.bat" >nul || exit /b 1
if defined KEEP_VCPKG set "VCPKG_ROOT=%KEEP_VCPKG%"
cd /d "%~dp0"
cmake --preset build-release-msvc-vr || exit /b 1
cmake --build --preset release-msvc-vr || exit /b 1
