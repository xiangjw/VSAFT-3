How to use in WinSurf (VS Code‑like)

Initialize Intel oneAPI 2025.3 environment so icx is on PATH:


Run "%ProgramFiles(x86)%\Intel\oneAPI\setvars.bat" (or oneapi-vars.bat) in the terminal before configuring; or
If WinSurf supports the VS Code extension model, use Intel’s Environment Configurator extension to initialize setvars.bat for all tasks/terminals.


In WinSurf’s command palette/build UI:


Select Configure Preset → win-intel-debug (or win-intel-release).
Build using build-debug (or build-release).