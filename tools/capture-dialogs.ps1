# Screenshot the main dialogs of the built app: tools\capture-dialogs.ps1 [-Themes default,dark,blue] [-OutDir tools\out]
# Needs agent-desktop (see docs/AGENT_DESKTOP.md). Loads tests\data\test1.vsp. Restores the clipboard and sets the theme back to default.
param([string[]]$Themes = @('default', 'dark', 'blue'), [string]$OutDir = (Join-Path $PSScriptRoot 'out'))
$ErrorActionPreference = 'Stop'
Add-Type -AssemblyName System.Drawing
$root = Split-Path $PSScriptRoot
$rel = Join-Path $root 'binaries\Release'
$project = Join-Path $root 'tests\data\test1.vsp'
$themeKey = 'HKCU:\Software\Dr. Yeh\VSAFT3\Theme'
New-Item -ItemType Directory -Force $OutDir | Out-Null

# agent-desktop prints JSON; a failure ("ok": false) must stop the run, not look like an empty result
function Invoke-AgentDesktop {
  $r = (& agent-desktop @args | Out-String | ConvertFrom-Json)
  if (-not $r.ok) { throw "agent-desktop $($args -join ' ') failed: $($r.error.message)" }
  $r
}
function Get-AppWindows { (Invoke-AgentDesktop list-windows --app VSaft3.exe).data }
function Get-Buttons($name) { (Invoke-AgentDesktop find --app VSaft3.exe --name $name).data.matches | Where-Object role -eq 'button' }
function Select-Tab($name) {
  $t = (Invoke-AgentDesktop find --app VSaft3.exe --name $name).data.matches | Where-Object role -eq 'tab' | Select-Object -First 1
  Invoke-AgentDesktop click $t.ref_id | Out-Null; Start-Sleep 2
}

function Open-Project {
  for ($i = 0; $i -lt 4; $i++) {
    $main = (Get-AppWindows)[0]
    Start-Job { agent-desktop press ctrl+o --app VSaft3.exe --window-id $using:main.id } | Out-Null
    $dlg = $null
    for ($j = 0; $j -lt 6 -and -not $dlg; $j++) { Start-Sleep 1; $dlg = Get-AppWindows | Where-Object id -ne $main.id | Select-Object -First 1 }
    if ($dlg) {
      Start-Sleep 1
      Invoke-AgentDesktop clipboard-set $project | Out-Null
      foreach ($k in 'ctrl+a', 'ctrl+v') { Invoke-AgentDesktop press $k --app VSaft3.exe --window-id $dlg.id | Out-Null }
      Start-Sleep 1; Invoke-AgentDesktop press return --app VSaft3.exe --window-id $dlg.id | Out-Null; Start-Sleep 4
    }
    $w = Get-AppWindows | Where-Object title -match 'test1' | Select-Object -First 1
    if ($w) { return $w }
  }
  throw 'could not open test1.vsp'
}

function Save-DialogShot($theme, $name, $ref, $mainId) {
  Start-Job { agent-desktop click $using:ref | Out-Null } | Out-Null
  $d = $null
  for ($j = 0; $j -lt 6 -and -not $d; $j++) { Start-Sleep 1; $d = Get-AppWindows | Where-Object id -ne $mainId | Select-Object -First 1 }
  if (-not $d) { Write-Warning "no dialog for $name"; return }
  Start-Sleep 1
  $b = $d.bounds
  $bmp = New-Object System.Drawing.Bitmap ([int]$b.width), ([int]$b.height)
  $g = [System.Drawing.Graphics]::FromImage($bmp)
  $g.CopyFromScreen([int]$b.x, [int]$b.y, 0, 0, $bmp.Size)
  $file = Join-Path $OutDir "$theme-$name.png"
  $bmp.Save($file); $g.Dispose(); $bmp.Dispose()
  "saved $file ($($d.title))"
  Invoke-AgentDesktop press escape --app VSaft3.exe --window-id $d.id | Out-Null; Start-Sleep 2
  Get-Job | Remove-Job -Force
}

$clip = Get-Clipboard -Raw
try {
  foreach ($theme in $Themes) {
    Stop-Process -Name VSaft3 -Force -ErrorAction SilentlyContinue
    Set-ItemProperty $themeKey -Name 'current theme' -Value $theme
    Start-Process (Join-Path $rel 'VSaft3.exe') -WorkingDirectory $rel; Start-Sleep 6
    $main = Open-Project
    Select-Tab 'Settings'
    Save-DialogShot $theme 'bc-add' (Get-Buttons 'Add')[1].ref_id $main.id
    Save-DialogShot $theme 'ic-edit' (Get-Buttons 'Edit')[-1].ref_id $main.id
    Select-Tab 'Control'
    $w = Get-Buttons 'Add well' | Select-Object -First 1
    if ($w) { Save-DialogShot $theme 'well-add' $w.ref_id $main.id }
  }
} finally {
  Stop-Process -Name VSaft3 -Force -ErrorAction SilentlyContinue
  Set-ItemProperty $themeKey -Name 'current theme' -Value 'default'
  if ($clip) { Set-Clipboard $clip }
}
