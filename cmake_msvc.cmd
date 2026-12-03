@echo off
setlocal

rem Configure a Visual Studio Ninja build using the repository CMake presets.
rem Usage: cmake_msvc.cmd [x64|x86] [debug|release]

set "ARCH=%~1"
set "CONFIG=%~2"

if "%ARCH%"=="" set "ARCH=x64"
if "%CONFIG%"=="" set "CONFIG=debug"

if /i "%ARCH%"=="x64" (
    set "PRESET_ARCH=win64"
) else if /i "%ARCH%"=="x86" (
    set "PRESET_ARCH=win86"
) else (
    echo Usage: cmake_msvc.cmd [x64^|x86] [debug^|release]
    exit /b 2
)

if /i "%CONFIG%"=="debug" (
    set "PRESET=%PRESET_ARCH%-debug"
) else if /i "%CONFIG%"=="release" (
    set "PRESET=%PRESET_ARCH%-release"
) else (
    echo Usage: cmake_msvc.cmd [x64^|x86] [debug^|release]
    exit /b 2
)

call "%~dp0.vscode\scripts\devcmd.cmd" "%ARCH%" "%PRESET%" configure
exit /b %ERRORLEVEL%
