# GUI testing with agent-desktop

Run `agent-desktop skills get desktop` and `agent-desktop skills get platform` first. Use `docs/SMOKE_TEST.md` for the checklist and log each run in its result table. `tools/capture-dialogs.ps1 [-Themes default,dark,blue]` screenshots the main dialogs into the git-ignored `tools/out`.

Launch the application with its self-contained runtime:

```powershell
$rel = 'F:\source\vsaft\binaries\Release'
Start-Process "$rel\VSaft3.exe" -WorkingDirectory $rel
```

If it exits with `0xc0000135`, copy the missing DLL into `binaries\Release` (VTK from `F:\VTK-9.6.2\oneapi-release\bin`, Intel from `D:\Programs\Intel\oneAPI\{compiler,mkl,tbb}`). For a stale Qt plugin crash `0xc0000409`, run `F:\Qt\6.12.1\msvc2022_64\bin\windeployqt6.exe --force binaries\Release\VSaft3.exe`.

- Use `--headed` only with the user's explicit approval. Do not loosen the agent-desktop DACL.
- Quote refs in PowerShell: `'@s1abc:e12'`. `click` has no `--app`; `press` does (`--app VSaft3.exe --window-id <id>`).
- Take the window id from `agent-desktop list-windows`; ids change on every launch. Native dialogs have no UIA controls: `clipboard-set <path>`, `press ctrl+a`, `press ctrl+v`, wait a second for the dialog to be ready, then `press return`.
- A click that opens a modal dialog blocks: run it in `Start-Job`.
- Qt classic menu popups are not exposed to accessibility, and keyboard driving is unreliable (`v` is a mnemonic for both "Save View" and "Set View"). With `--headed` approval, drive menus by mouse: copy the window area from the screen (`Graphics.CopyFromScreen(289, 300, ...)` at the window's bounds, which includes popups that `agent-desktop screenshot` omits), read item positions off that image, and click with `mouse-click --xy (bounds.x + px, bounds.y + py) --headed`. Open one level at a time and re-capture. Otherwise use toolbar buttons.
- `$h`, `H` and similar aliases collide in PowerShell (`H` is `Get-History`); give helpers Verb-Noun names.
- Save and restore the user's clipboard around use. Close the app you launched. Keep screenshots out of commits.
- `private file DACL grants an untrusted principal` means a Codex sandbox added an ACL entry under `$env:USERPROFILE\.agent-desktop`: run `icacls "$env:USERPROFILE\.agent-desktop" /remove:g 'MSI\CodexSandboxUsers' /T`.
- A theme test changes `HKCU:\Software\Dr. Yeh\VSAFT3\Theme` (`current theme`): set it back to `default` afterwards.
