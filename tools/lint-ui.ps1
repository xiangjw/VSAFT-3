# Mechanical rules. Exits 1 and lists every hit when one is broken.
$src = Join-Path $PSScriptRoot '..\GUI\src'
$tests = Join-Path $PSScriptRoot '..\tests'
$rules = @(
  @{ Dir = $src; Name = 'unit suffix on a spin box (units stay out of the UI)'; Pattern = 'setSuffix\("\s' },
  @{ Dir = $src; Name = 'unit in a UI label or header, e.g. "(m)"';            Pattern = '"[^"]*\((m|m/s|mg/L|mg/L/s|ft)\)' },
  @{ Dir = $src; Name = 'hard-coded item colour (use QSS roles via Theme::setRole)'; Pattern = 'setBackground\(QColor\(' },
  @{ Dir = $tests; Name = 'debug print to stderr left in a test'; Pattern = 'fprintf\(stderr' }
)
$bad = 0
foreach ($r in $rules) {
  # The exported file header in InitialConditionPanel.cpp is a file format, not UI text
  $hits = Get-ChildItem $r.Dir -Filter *.cpp | Select-String -Pattern $r.Pattern |
          Where-Object { $_.Line -notmatch '# Format:' }
  foreach ($h in $hits) { "$($h.Filename):$($h.LineNumber): $($r.Name)"; $bad++ }
}
if ($bad) { exit 1 } else { 'lint-ui: ok' }
