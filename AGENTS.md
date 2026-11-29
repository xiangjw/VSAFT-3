# Agent notes

## Verify

Run `check.bat` to build every target, run `ctest`, and run `tools/lint-ui.ps1` (unit-free UI text and colours from QSS roles). The shared `runtime_deploy` target stages Qt, Qt Test, the Qt platform plugins, Intel/MKL and VTK for `VSaft3`, `RUNSLE3D` and the tests. They run from `binaries\Release` without PATH setup. Add each new test executable to `TEST_TARGETS` in `tests/CMakeLists.txt` so a standalone build stages its runtime.
`tools/capture-dialogs.ps1 [-Themes default,dark,blue]` screenshots the main dialogs into the git-ignored `tools/out`.

## GUI testing with agent-desktop

[agent-desktop](https://github.com/vercel-labs/agent-desktop) is installed. Run `agent-desktop skills get desktop` and `agent-desktop skills get platform` first.
The manual checklist is `docs/SMOKE_TEST.md`; log each run in its result table.

Launch the app (the build output folder is self-contained, so no PATH setup is needed):

```powershell
$rel = 'F:\source\vsaft\binaries\Release'
Start-Process "$rel\VSaft3.exe" -WorkingDirectory $rel
```

If it exits with `0xc0000135` a DLL is missing. Copy it into `binaries\Release` (VTK from `F:\VTK-9.6.2\oneapi-release\bin`, Intel from `D:\Programs\Intel\oneAPI\{compiler,mkl,tbb}`).
A stale Qt plugin crashes startup with `0xc0000409`: run `F:\Qt\6.12.1\msvc2022_64\bin\windeployqt6.exe --force binaries\Release\VSaft3.exe`.

Rules and gotchas:
- `--headed` (real keyboard/mouse input) only with the user's explicit approval. Do not loosen the agent-desktop DACL.
- Quote refs in PowerShell: `'@s1abc:e12'`. `click` has no `--app`; `press` does (`--app VSaft3.exe --window-id <id>`).
- Take the window id from `agent-desktop list-windows`; ids change on every launch. Native dialogs have no UIA controls: `clipboard-set <path>`, `press ctrl+a`, `press ctrl+v`, wait a second for the dialog to be ready, then `press return`.
- A click that opens a modal dialog blocks: run it in `Start-Job`.
- Qt classic menu popups are not exposed to accessibility, and keyboard driving is unreliable (`v` is a mnemonic for both "Save View" and "Set View"). With `--headed` approval, drive menus by mouse: copy the window area from the screen (`Graphics.CopyFromScreen(289, 300, ...)` at the window's bounds, which includes popups that `agent-desktop screenshot` omits), read item positions off that image, and click with `mouse-click --xy (bounds.x + px, bounds.y + py) --headed`. Open one level at a time and re-capture. Otherwise use toolbar buttons.
- `$h`, `H` and similar aliases collide in PowerShell (`H` is `Get-History`); give helpers Verb-Noun names.
- Save and restore the user's clipboard around use. Close the app you launched. Keep screenshots out of commits.
- `private file DACL grants an untrusted principal` means a Codex sandbox added an ACL entry under `$env:USERPROFILE\.agent-desktop`: run `icacls "$env:USERPROFILE\.agent-desktop" /remove:g 'MSI\CodexSandboxUsers' /T`.
- A theme test changes `HKCU:\Software\Dr. Yeh\VSAFT3\Theme` (`current theme`): set it back to `default` afterwards.
