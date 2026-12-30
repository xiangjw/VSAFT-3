$ErrorActionPreference = 'Stop'
$stage = Join-Path $PSScriptRoot 'obj\stage'
foreach ($file in 'VSaft3.exe', 'RUNSLE3D.exe', 'SLE3D.dll', 'platforms\qwindows.dll', 'vcruntime140.dll', 'README.md', 'INSTALL.md', 'VSAFT3_Manual.pptx', 'Examples\test1.vsp', 'Examples\test2.vsp') {
    if (-not (Test-Path -LiteralPath (Join-Path $stage $file) -PathType Leaf)) {
        throw "Installer staging is missing $file"
    }
}
if (Get-ChildItem -LiteralPath $stage -File | Where-Object { $_.Name -match '^(tst_|smoke_test|VSaft3\.before-)' }) {
    throw 'Installer staging contains test or backup executables'
}
