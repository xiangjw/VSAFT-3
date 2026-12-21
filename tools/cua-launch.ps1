# Launch VSAFT and resolve its visible main window by the launched process ID.
[CmdletBinding()]
param(
  [string]$ReleaseDirectory = (Join-Path $PSScriptRoot '..\binaries\Release'),
  [ValidateRange(1, 300)][int]$TimeoutSeconds = 30
)

Set-StrictMode -Version Latest

$release = (Resolve-Path -LiteralPath $ReleaseDirectory -ErrorAction Stop).Path
$executable = Join-Path $release 'VSaft3.exe'
if (-not (Test-Path -LiteralPath $executable -PathType Leaf)) {
  throw "VSaft3.exe was not found at $executable"
}

$daemonStatus = & cua-driver status 2>&1
if ($LASTEXITCODE -ne 0) {
  throw "Cua Driver daemon is not running. Start it with 'cua-driver serve'.`n$($daemonStatus -join [Environment]::NewLine)"
}

$vsaft = Start-Process -FilePath $executable -WorkingDirectory $release -PassThru
$session = "vsaft-smoke-$($vsaft.Id)"
$resolved = $false
$deadline = [DateTime]::UtcNow.AddSeconds($TimeoutSeconds)

try {
  do {
    if ($vsaft.HasExited) {
      throw "VSaft3.exe exited before an on-screen window appeared (exit code $($vsaft.ExitCode))."
    }

    $request = @{
      pid = $vsaft.Id
      on_screen_only = $true
      session = $session
    } | ConvertTo-Json -Compress
    $response = $request | & cua-driver call list_windows
    if ($LASTEXITCODE -ne 0) {
      throw "Cua Driver could not list windows for process $($vsaft.Id)."
    }

    $payload = $response | ConvertFrom-Json
    $windows = if ($payload.PSObject.Properties.Name -contains 'windows') {
      @($payload.windows)
    } else {
      @($payload)
    }
    $candidates = @($windows | Where-Object {
      $_.pid -eq $vsaft.Id -and $_.is_on_screen -and -not $_.minimized
    })
    $mainWindows = @($candidates | Where-Object {
      ($_.PSObject.Properties.Name -contains 'title') -and ([string]$_.title -like 'VSAFT3 - *')
    })
    if ($mainWindows.Count -gt 0) {
      $ranked = @($mainWindows | Where-Object { $null -ne $_.z_index } | Sort-Object z_index -Descending)
      $window = if ($ranked.Count -gt 0) { $ranked[0] } else { $mainWindows[0] }
      [pscustomobject]@{
        ProcessId = $vsaft.Id
        WindowId = [long]$window.window_id
        Session = $session
        Title = $window.title
        ReleaseDirectory = $release
      } | ConvertTo-Json -Compress
      $resolved = $true
      return
    }

    Start-Sleep -Milliseconds 500
  } while ([DateTime]::UtcNow -lt $deadline)

  throw "No non-minimized on-screen VSAFT window appeared for process $($vsaft.Id) within $TimeoutSeconds seconds."
}
finally {
  if (-not $resolved -and -not $vsaft.HasExited) {
    if ($vsaft.MainWindowHandle -ne 0) {
      $vsaft.CloseMainWindow() | Out-Null
    }
    if (-not $vsaft.WaitForExit(2000)) {
      Stop-Process -Id $vsaft.Id -Force
    }
  }
}
