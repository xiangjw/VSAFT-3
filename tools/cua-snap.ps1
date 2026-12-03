# Snapshot one window through Cua Driver: writes <Name>.png and <Name>.json to -OutDir and prints a short
# element list as "token | role | label | value | frame". Pass -Filter (regex over role, label, value) to
# narrow it; at most -Max rows print, so a dialog with 60 list items does not flood the log.
param(
  [Parameter(Mandatory)][int]$ProcessId,
  [Parameter(Mandatory)][long]$WindowId,
  [string]$Name = 'vsaft',
  [string]$OutDir = $env:TEMP,
  [string]$Filter = '',
  [int]$Max = 40
)
$state = @{ pid = $ProcessId; window_id = $WindowId; session = "vsaft-smoke-$ProcessId"; tree_format = 'elements' } |
  ConvertTo-Json -Compress |
  cua-driver call get_window_state --screenshot-out-file (Join-Path $OutDir "$Name.png") | ConvertFrom-Json
$state | ConvertTo-Json -Depth 8 | Out-File (Join-Path $OutDir "$Name.json")
$els = @($state.elements)
if ($Filter) { $els = @($els | Where-Object { "$($_.role) $($_.label) $($_.value)" -match $Filter }) }
$els | Select-Object -First $Max | ForEach-Object {
  "{0} | {1} | {2} | {3} | {4}" -f $_.element_token, $_.role, $_.label, $_.value, ($_.screenshot_frame | ConvertTo-Json -Compress)
}
if ($els.Count -gt $Max) { "... $($els.Count - $Max) more; narrow with -Filter" }
