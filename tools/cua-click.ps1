# Click in one window through Cua Driver: by -Token from a fresh snapshot, or by -X/-Y in screenshot pixels.
# Delivery is background unless -Foreground is given; foreground input needs the user's approval.
param(
  [Parameter(Mandatory)][int]$ProcessId,
  [Parameter(Mandatory)][long]$WindowId,
  [string]$Token = '',
  [int]$X,
  [int]$Y,
  [switch]$Foreground
)
$mode = if ($Foreground) { 'foreground' } else { 'background' }
$a = @{ target = @{ kind = 'window'; pid = $ProcessId; window_id = $WindowId }; session = "vsaft-smoke-$ProcessId"; delivery_mode = $mode }
if ($Token) { $a.element_token = $Token } else { $a.x = $X; $a.y = $Y }
$a | ConvertTo-Json -Depth 4 -Compress | cua-driver call click
