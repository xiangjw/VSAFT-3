# GUI smoke tests with Cua Driver

Use the Windows CLI from a signed-in desktop session. Run the PowerShell examples from the repository root. The steps below were verified with Cua Driver 0.69.1 and the VSAFT Release build. Follow the [smoke checklist](SMOKE_TEST.md) for expected behavior and record the checks you ran.

## Start a test run

1. Install Cua Driver using the [Windows quickstart](https://cua.ai/docs/cua-driver/quickstart). For an on-demand CLI setup, download the Windows installer and run it with `-NoAutoStart -NoConnect -NoTest`. Confirm that `cua-driver --version` runs in a new PowerShell terminal.
2. Build the Release application using `check.bat`. Start `cua-driver serve --no-overlay` in a desktop terminal. In the test terminal, use `cua-driver status` to confirm the daemon is running and `cua-driver doctor` to check the interactive session. [Local verification](CI.md#local-verification)
3. Create a scratch directory for project copies and screenshots. Record the original VSAFT settings under `HKCU\Software\Dr. Yeh\VSAFT3` before launch if they exist. Opening a project updates recent files and closing the app saves the last project, window geometry, and theme.
4. Launch VSAFT from its Release runtime directory. Use the PID of the process you launched to find its main window.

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

Repeat `list_windows` after the splash screen closes if the main window is missing. If the executable exits at launch, check that [the Release runtime was staged](CI.md#local-verification).

## Snapshot and act

1. Copy the main window ID from `list_windows` into `$windowId` below. Read the accessibility tree and PNG together with `get_window_state`. Reuse the same session label for snapshots and actions.
2. Prefer a fresh `element_token` for accessible buttons. For viewport input and menu fallbacks, take `x` and `y` from the current PNG or an element's `screenshot_frame`. Coordinates are relative to the delivered image, including any downscaling. At 150% display scaling, use the screenshot pixels directly.
3. Target the exact window with `delivery_mode = 'background'`. Obtain explicit approval before using `foreground`. After each action, read the application again and check the expected window, value, status text, or viewport change. A successful call with `effect: unverifiable` only confirms delivery was attempted.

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

- **Native Open dialog.** Start with the toolbar coordinate click above. Use `list_windows` again for the **Open Project** dialog's ID and snapshot that window. Pass its **File name** edit token and the absolute path of the scratch project to `type_text` with `target`, `session`, and `delivery_mode` as above. Confirm the value from a fresh dialog snapshot. Invoke the confirmation **Open** button using its fresh token, identified by its position at the bottom right. Confirm that the dialog closes and VSAFT's title shows the project name. This path uses UI Automation for text entry.
- **Blocked Open call.** On the verified build, clicking the toolbar by element token left the driver call waiting inside the modal dialog. Dismiss that test dialog and resnapshot the main window before retrying by coordinates. When the dialog first appears, allow its controls to populate before reading the filename field.
- **Qt menus.** Open one menu level at a time with a screenshot-coordinate click. Refresh the main-window snapshot at each level. Use the open menu items' `screenshot_frame` when the PNG omits the popup. For **View → Set View → Front** or **Top**, check the status bar immediately. Use the **Camera → View** picker to test actual camera movement.
- **VTK picking.** Start with **Cells** or **Nodes** and confirm the mode change before sending viewport clicks. For a polygon, enable **Polygon**, wait for the drawing prompt, and capture the rendered grid. Click each vertex in background mode and click the first point again to close. Confirm that the selected cells or nodes are highlighted and the drawing prompt returns to the appropriate picking prompt. For hover tests, verify that VSAFT's **Inspect** panel changes. The driver's `move_cursor` command moves only its overlay.

Run `cua-driver describe <tool>` for the installed version's input schema. See the [Cua Driver action ladder](https://cua.ai/docs/cua-driver/concepts/how-cua-driver-works#the-action-ladder) for interpreting action results.

## Finish the test

Close the VSAFT instance you launched, discarding test edits, and confirm it exited. Restore the VSAFT settings changed by the run from the recorded baseline after the app closes. Stop the daemon with `cua-driver stop` if you started it for this run. Keep screenshots and settings backups in scratch storage. Record the build commit, driver version, delivery mode, and observed results in the [smoke-test log](SMOKE_TEST.md#result-log).
