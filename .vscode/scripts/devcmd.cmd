@echo off
setlocal

rem Set up MSVC and run a CMake preset from src/.
rem Usage:
rem   devcmd.cmd x64|x86 [preset] [build|configure|clean|test]
rem With no preset, this opens an MSVC developer shell in src/.

set "ARCH=%~1"
set "PRESET=%~2"
set "ACTION=%~3"

if /i "%ARCH%"=="x86" (
    set "VCARCH=x86"
) else if /i "%ARCH%"=="x64" (
    set "VCARCH=x64"
) else (
    echo Usage: devcmd.cmd x64^|x86 [preset] [build^|configure^|clean^|test]
    exit /b 2
)

set "VSWHERE=%ProgramFiles(x86)%\Microsoft Visual Studio\Installer\vswhere.exe"
if not exist "%VSWHERE%" set "VSWHERE=%ProgramFiles%\Microsoft Visual Studio\Installer\vswhere.exe"
if not exist "%VSWHERE%" (
    echo Visual Studio vswhere.exe was not found.
    exit /b 1
)

for /f "usebackq tokens=*" %%i in (`"%VSWHERE%" -latest -products * -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath`) do set "VSROOT=%%i"
if not defined VSROOT (
    echo Visual Studio C++ tools were not found. Install the Desktop C++ workload.
    exit /b 1
)

call "%VSROOT%\VC\Auxiliary\Build\vcvarsall.bat" %VCARCH%
if errorlevel 1 exit /b 1

pushd "%~dp0..\..\src"
if errorlevel 1 exit /b 1

if not defined PRESET (
    rem Keep the directory and developer environment for the interactive shell.
    exit /b 0
)

if "%ACTION%"=="" set "ACTION=build"
if /i "%ACTION%"=="build" goto build
if /i "%ACTION%"=="configure" goto configure
if /i "%ACTION%"=="clean" goto clean
if /i "%ACTION%"=="test" goto test

echo Unknown action: %ACTION%
set "RESULT=2"
goto finish

:build
cmake --preset "%PRESET%"
if errorlevel 1 goto failed
cmake --build --preset "%PRESET%" --parallel 4
goto finished

:configure
cmake --preset "%PRESET%"
goto finished

:clean
cmake --build --preset "%PRESET%" --target clean
goto finished

:test
ctest --test-dir "build/%PRESET%" --output-on-failure --timeout 180
goto finished

:failed
set "RESULT=%ERRORLEVEL%"
goto finish

:finished
set "RESULT=%ERRORLEVEL%"

:finish
popd
exit /b %RESULT%
