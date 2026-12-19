# Mechanical rules. Exits 1 and lists every hit when one is broken.
$src = Join-Path $PSScriptRoot '..\GUI\src'
$tests = Join-Path $PSScriptRoot '..\tests'
$sources = 'GUI\src', 'GUI\include', 'Model\src', 'Model\include' | ForEach-Object { Join-Path $PSScriptRoot "..\$_" }
$rules = @(
  @{ Dir = $src; Name = 'unit suffix on a spin box (units stay out of the UI)'; Pattern = 'setSuffix\("\s' },
  @{ Dir = $src; Name = 'unit in a UI label or header, e.g. "(m)"';            Pattern = '"[^"]*\((m|m/s|mg/L|mg/L/s|ft)\)' },
  @{ Dir = $src; Name = 'hard-coded item colour (use QSS roles via Theme::setRole)'; Pattern = 'setBackground\(QColor\(' },
  @{ Dir = $tests; Name = 'debug print to stderr left in a test'; Pattern = 'fprintf\(stderr' }
  # The marker comments record an edit that is done; a comment should describe the code as it is
  @{ Dir = $sources; Filter = '*.cpp','*.h'; Name = 'edit-marker comment (check mark + ADD/NEW/REMOVED)'; Pattern = '\u2705\s*(ADD THIS|ADDED|ADD|NEW|REMOVED)\b' }
)
$bad = 0
foreach ($r in $rules) {
  # The exported file header in InitialConditionPanel.cpp is a file format, not UI text
  $filter = if ($r.Filter) { $r.Filter } else { '*.cpp' }
  $hits = Get-ChildItem $r.Dir -Include $filter -Recurse | Select-String -Encoding utf8 -Pattern $r.Pattern |
          Where-Object { $_.Line -notmatch '# Format:' }
  foreach ($h in $hits) { "$($h.Filename):$($h.LineNumber): $($r.Name)"; $bad++ }
}
# .gitattributes keeps the index LF; a CR in a committed text file means normalization was bypassed
foreach ($l in (git -C $PSScriptRoot ls-files --eol)) {
  if ($l -match '^i/(crlf|mixed)\s') { "$($l.Split("`t")[1]): CR line endings in the index"; $bad++ }
}
# A scripted edit can drop or add a UTF-8 BOM, which rewrites the first line of a committed file. Compare each
# modified file's BOM with its HEAD version. New files have no HEAD version and are skipped.
$root = Join-Path $PSScriptRoot '..'
function Test-Utf8Bom([byte[]]$bytes) { $bytes.Length -ge 3 -and $bytes[0] -eq 0xEF -and $bytes[1] -eq 0xBB -and $bytes[2] -eq 0xBF }
$headCopy = [IO.Path]::GetTempFileName()
foreach ($rel in (git -C $root diff --name-only --diff-filter=M HEAD)) {
  cmd /c "git -C `"$root`" show `"HEAD:$rel`" > `"$headCopy`""
  $wasBom = Test-Utf8Bom ([IO.File]::ReadAllBytes($headCopy))
  $isBom = Test-Utf8Bom ([IO.File]::ReadAllBytes((Join-Path $root $rel)))
  if ($wasBom -ne $isBom) { "${rel}: UTF-8 BOM $(if ($wasBom) { 'removed' } else { 'added' }) since HEAD"; $bad++ }
}
Remove-Item -LiteralPath $headCopy -ErrorAction SilentlyContinue
if ($bad) { exit 1 } else { 'lint-ui: ok' }
