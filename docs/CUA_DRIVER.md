# GUI smoke tests with Cua Driver

Use the Windows CLI from a signed-in desktop session. Run the PowerShell examples from the repository root. The steps below were verified with Cua Driver 0.69.1 and the VSAFT Release build. Follow the [smoke checklist](SMOKE_TEST.md) for expected behavior and record the checks you ran.

## Start a test run

1. Install Cua Driver using the [Windows quickstart](https://cua.ai/docs/cua-driver/quickstart). For an on-demand CLI setup, download the Windows installer and run it with `-NoAutoStart -NoConnect -NoTest`. Confirm that `cua-driver --version` runs in a new PowerShell terminal.
2. Build the Release application using `check.bat`. Start `cua-driver serve --no-overlay` in a desktop terminal. In the test terminal, use `cua-driver status` to confirm the daemon is running and `cua-driver doctor` to check the interactive session. [Local verification](CI.md#local-verification)
3. Create a scratch directory for project copies and screenshots. Record the original VSAFT settings under `HKCU\Software\Dr. Yeh\VSAFT3` before launch if they exist. Opening a project updates recent files and closing the app saves the last project, window geometry, and theme.
4. Launch VSAFT from its Release runtime directory with a visible window. Background delivery controls how input is sent; it does not mean launching the application hidden. Use the PID of the process you launched to find its main window.

For the common launch and discovery step, use the helper below. It checks that the Cua Driver daemon is running, launches `VSaft3.exe`, polls `list_windows` with the launched PID, and prints the selected visible window as JSON. It avoids stale windows and waits through the splash screen:

```powershell
$run = .\tools\cua-launch.ps1 | ConvertFrom-Json
$run
$ProcessId = [int]$run.ProcessId
$windowId = [long]$run.WindowId
$session = $run.Session
```

The helper fails with a diagnostic if the daemon is unavailable, the process exits, or no non-minimized on-screen window appears before the timeout. Continue with `tools/cua-snap.ps1` after assigning `$ProcessId` and `$windowId`.

If the helper is unavailable, use this manual launch and discovery fallback:

```powershell
$scratch = Join-Path $env:TEMP ('vsaft-smoke-' + [guid]::NewGuid().ToString('N'))
New-Item -ItemType Directory -Path $scratch | Out-Null
Copy-Item -LiteralPath 'tests/data/test2.vsp' -Destination $scratch

$settingsBackup = Join-Path $scratch 'vsaft-settings.reg'
if (Test-Path 'HKCU:\Software\Dr. Yeh\VSAFT3') {
    reg.exe export 'HKCU\Software\Dr. Yeh\VSAFT3' $settingsBackup /y
    if ($LASTEXITCODE -ne 0) { throw 'Could not back up VSAFT settings' }
}

$release = (Resolve-Path 'binaries/Release').Path
$vsaft = Start-Process -FilePath (Join-Path $release 'VSaft3.exe') -WorkingDirectory $release -PassThru
$session = "vsaft-smoke-$($vsaft.Id)"

@{ pid = $vsaft.Id; on_screen_only = $true } | ConvertTo-Json -Compress |
    cua-driver call list_windows
```

Repeat `list_windows` after the splash screen closes if the main window is missing. A hidden launch can leave the process running without an accessible on-screen window; relaunch it normally before testing. If the executable exits at launch, check that [the Release runtime was staged](CI.md#local-verification).

If the window disappears from driver results, confirm the launched PID is still running, then rerun `cua-driver status`, `cua-driver doctor`, and `list_windows` for that PID. Start a fresh snapshot and use the currently reported window ID; modal dialogs have their own IDs. If the window or its controls remain unavailable in background mode, record the last successful step and mark the affected checks unverified. Foreground input still requires explicit approval.

## Snapshot and act

1. Copy the main window ID from `list_windows` into `$windowId` below. Read the accessibility tree and PNG together with `get_window_state`. Reuse the same session label for snapshots and actions.
2. Prefer a fresh `element_token` for accessible buttons. For viewport input and menu fallbacks, take `x` and `y` from the current PNG or an element's `screenshot_frame`. Coordinates are relative to the delivered image, including any downscaling. At 150% display scaling, use the screenshot pixels directly.
3. Target the exact window with `delivery_mode = 'background'`. Obtain explicit approval before using `foreground`. After each action, read the application again and check the expected window, value, status text, or viewport change. A successful call with `effect: unverifiable` only confirms delivery was attempted. Qt may update after the first snapshot; take another snapshot before concluding that an action failed or repeating it.

```powershell
# Set $windowId to the VSAFT main window ID reported by list_windows.
$snapshotArgs = @{
    pid = $vsaft.Id
    window_id = $windowId
    session = $session
    tree_format = 'elements'
}
$state = $snapshotArgs | ConvertTo-Json -Compress |
    cua-driver call get_window_state --screenshot-out-file (Join-Path $scratch 'vsaft.png') |
    ConvertFrom-Json

# The toolbar Open button works best through its screenshot coordinates.
$openButton = $state.elements | Where-Object { $_.role -eq 'Button' -and $_.label -eq 'Open' }
if (@($openButton).Count -ne 1 -or -not $openButton.screenshot_frame) {
    throw 'Find the toolbar Open button in a fresh snapshot'
}
$frame = $openButton.screenshot_frame
$clickArgs = @{
    target = @{ kind = 'window'; pid = $vsaft.Id; window_id = $windowId }
    session = $session
    delivery_mode = 'background'
    x = [int]($frame.x + $frame.w / 2)
    y = [int]($frame.y + $frame.h / 2)
}
$clickArgs | ConvertTo-Json -Depth 4 -Compress | cua-driver call click
```

## Dialogs, menus, and picking

Snapshot and click through `tools/cua-snap.ps1` (writes the PNG and JSON, prints a capped, filterable element list) and `tools/cua-click.ps1` (background unless `-Foreground`). Both take `-ProcessId` and `-WindowId`.

- **Native Open dialog.** Start with the toolbar coordinate click above. Use `list_windows` again for the **Open Project** dialog's ID and snapshot that window. Pass its **File name** edit token and the absolute path of the scratch project to `type_text` with `target`, `session`, and `delivery_mode` as above. Confirm the value from a fresh dialog snapshot. Invoke the confirmation **Open** button using its fresh token, identified by its position at the bottom right. Confirm that the dialog closes and VSAFT's title shows the project name. This path uses UI Automation for text entry. Pass `target` as `@{ kind = 'window'; pid; window_id }`: a bare `pid` fails for `type_text` and `press_key`. A background click can return `background_unavailable` or a UIA timeout even when the dialog opens, so re-list windows before retrying.
- **Native dialog timeout.** Both element and coordinate clicks can time out after opening **Open Project** or **Save Project As**. Run `list_windows` for the test PID before retrying. If the modal already exists, snapshot it separately and wait for the filename field. If the tree stays empty, complete or dismiss the dialog by hand, or obtain approval to try foreground input. Record a blocked background check when neither route is available.
- **Dialog with an empty tree.** Pass the full path to `type_text` and send `press_key` Return, both targeted at the dialog's own `window_id` from `list_windows`.
- **Combo box popup.** A background click does not open it. A foreground click (needs approval) opens the list as a separate window with its own `window_id`; snapshot that window and close it with Escape.
- **Qt menus.** Open one menu level at a time with a screenshot-coordinate click. Refresh the main-window snapshot at each level. Use the open menu items' `screenshot_frame` when the PNG omits the popup. For **View → Set View → Front** or **Top**, check the status bar immediately. Use the **Camera → View** picker to test actual camera movement. Mouse clicks on **Set View** and **Theme** items closed the popup without effect in the 2026-12-30 pass, so use the keyboard route for those: open the menu, press Down to the submenu's entry (**Set View** is the fifth Down from **View**'s first item), press Right to open the submenu, and press Down for the entry (the submenu opens on its first item). Press Enter to choose. Each popup is a new window with its own `window_id`; re-read it before sending keys, and send keys to that popup, not the main window. Confirm the result from the status bar.
- **VTK picking.** Start with **Cells** or **Nodes** and confirm the mode change before sending viewport clicks. For a polygon, enable **Polygon**, wait for the drawing prompt, and capture the rendered grid. Click each vertex in background mode and click the first point again to close. Confirm that the selected cells or nodes are highlighted and the drawing prompt returns to the appropriate picking prompt.
- **VTK hover.** Move the real pointer by hand and confirm each target in VSAFT's **Inspect** panel. Cua Driver's `move_cursor` moves its overlay. For a background-only run, record hover as unverified.

Run `cua-driver describe <tool>` for the installed version's input schema. See the [Cua Driver action ladder](https://cua.ai/docs/cua-driver/concepts/how-cua-driver-works#the-action-ladder) for interpreting action results.

## Finish the test

1. Close the test instance, discard project edits, and confirm it exited before restoring settings.
2. If the VSAFT registry key existed before launch, import the backup with `reg.exe import $settingsBackup`. Registry import merges values. Compare an export after the run with the original and remove any values or empty subkeys created by the test. Check `Files`, `Project`, `Geometry`, `Theme`, and `TecPlot`. A Result menu entry saves the Tecplot path it finds in the registry as `TecPlot Directory`; delete it when the baseline had none. If the VSAFT key was absent at launch, remove the key created by the test after verifying that it belongs to the test run. Verify the resulting key contents or absence against the baseline.
3. Stop the daemon with `cua-driver stop` if you started it for this run. Keep screenshots and settings backups in scratch storage. Record the build commit, driver version, delivery mode, and observed results in the [smoke-test log](SMOKE_TEST.md#result-log).
