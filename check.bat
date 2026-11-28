@echo off
rem Build everything, run the tests and the UI lint. Run from anywhere; exits non-zero on failure.
call "D:\Programs\Microsoft Visual Studio\18\Professional\VC\Auxiliary\Build\vcvars64.bat" >nul 2>nul
set "LIB=D:\Programs\Intel\oneAPI\compiler\2026.2\lib;%LIB%"
cd /d "%~dp0build\win-intel-release" || exit /b 1
cmake --build . || exit /b 1
ctest --output-on-failure || exit /b 1
powershell -NoProfile -ExecutionPolicy Bypass -File "%~dp0tools\lint-ui.ps1" || exit /b 1
