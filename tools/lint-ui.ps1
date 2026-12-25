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
# modified file's staged and working-tree copies with its HEAD version: the pre-commit hook commits the staged
# copy, check.bat usually runs before staging. New files have no HEAD version and are skipped.
$root = Join-Path $PSScriptRoot '..'
function Test-Utf8Bom([byte[]]$bytes) { $bytes.Length -ge 3 -and $bytes[0] -eq 0xEF -and $bytes[1] -eq 0xBB -and $bytes[2] -eq 0xBF }
$blobFile = [IO.Path]::GetTempFileName()
# cmd redirects the blob's raw bytes; a PowerShell 5.1 pipe would re-encode them
function Get-BlobBom([string]$spec) {
  cmd /c "git -C `"$root`" show `"$spec`" > `"$blobFile`""
  if ($LASTEXITCODE) { throw "lint-ui: git show $spec failed" }
  Test-Utf8Bom ([IO.File]::ReadAllBytes($blobFile))
}
try {
  $changed = @(git -C $root -c core.quotePath=false diff --name-only --no-renames --diff-filter=M --cached HEAD) +
             @(git -C $root -c core.quotePath=false diff --name-only --no-renames --diff-filter=M HEAD)
  foreach ($rel in ($changed | Sort-Object -Unique)) {
    $wasBom = Get-BlobBom "HEAD:$rel"
    $copies = @{ staged = Get-BlobBom ":$rel"; 'working tree' = Test-Utf8Bom ([IO.File]::ReadAllBytes((Join-Path $root $rel))) }
    foreach ($copy in $copies.Keys) {
      if ($copies[$copy] -ne $wasBom) { "${rel}: UTF-8 BOM $(if ($wasBom) { 'removed' } else { 'added' }) in the $copy copy"; $bad++ }
    }
  }
} finally { Remove-Item -LiteralPath $blobFile -ErrorAction SilentlyContinue }
# A smoke-log row added by this change must name its full 40-character commit hash, not "Uncommitted". Older rows predate the rule and are skipped.
# Check the staged copy too: the pre-commit hook commits the index, which can differ from the working tree.
$smokeAdds = @(git -C $root diff --cached HEAD -U0 --no-color -- docs/SMOKE_TEST.md) + @(git -C $root diff HEAD -U0 --no-color -- docs/SMOKE_TEST.md)
foreach ($l in ($smokeAdds | Sort-Object -Unique)) {
  if ($l -notmatch '^\+\| 20\d\d-\d\d-\d\d \| ([^|]*)\|') { continue }
  $commitCell = $Matches[1]
  if ($commitCell -match '(?i)uncommitted' -or $commitCell -notmatch '\b[0-9a-f]{40}\b') {
    "docs/SMOKE_TEST.md: new result-log row without a full 40-character commit hash: $($l.Substring(0, [Math]::Min(70, $l.Length)))"; $bad++
  }
}
if ($bad) { exit 1 } else { 'lint-ui: ok' }
