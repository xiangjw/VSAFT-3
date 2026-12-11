@echo off
setlocal
rem With no arguments, build all targets, run all tests, and lint the UI.
rem With a target, build just that target. With a CTest regex too, also run the matching tests.
if "%~1"=="" if not "%~2"=="" goto usage
if not "%~3"=="" goto usage

call "D:\Programs\Microsoft Visual Studio\18\Professional\VC\Auxiliary\Build\vcvars64.bat" >nul 2>nul
if errorlevel 1 goto setup_failed
set "LIB=D:\Programs\Intel\oneAPI\compiler\2026.2\lib;%LIB%"
set "build_dir=%~dp0build\win-intel-release"
if not "%~1"=="" goto focused
cmake --build "%build_dir%" || exit /b 1
ctest --test-dir "%build_dir%" --output-on-failure --no-tests=error || exit /b 1
powershell -NoProfile -ExecutionPolicy Bypass -File "%~dp0tools\lint-ui.ps1" || exit /b 1
exit /b 0

:focused
cmake --build "%build_dir%" --target "%~1" || exit /b 1
if "%~2"=="" goto target_only
ctest --test-dir "%build_dir%" --output-on-failure --no-tests=error -R "%~2" || exit /b 1
exit /b 0

:target_only
>&2 echo WARNING: built %~1 only. Tests and lint-ui were NOT run. This is not a full check.
exit /b 3

:setup_failed
>&2 echo Failed to initialize the Visual Studio x64 build environment.
exit /b 1

:usage
>&2 echo Usage: check.bat [build-target [ctest-regex]]
exit /b 2
