$ErrorActionPreference = 'Stop'
$root = Split-Path $PSScriptRoot -Parent
$bin = Join-Path $root 'binaries\Release'
$stage = Join-Path $PSScriptRoot 'obj\stage'

if (Test-Path -LiteralPath $stage) { Remove-Item -LiteralPath $stage -Recurse -Force }
New-Item -ItemType Directory -Path $stage -Force | Out-Null
foreach ($name in 'VSaft3.exe', 'RUNSLE3D.exe') {
    Copy-Item -LiteralPath (Join-Path $bin $name) -Destination $stage
}
Get-ChildItem -LiteralPath $bin -File -Filter '*.dll' | Copy-Item -Destination $stage
Get-ChildItem -LiteralPath $bin -File -Filter '*.mcr' | Copy-Item -Destination $stage
foreach ($dir in Get-ChildItem -LiteralPath $bin -Directory) {
    Copy-Item -LiteralPath $dir.FullName -Destination $stage -Recurse
}

$vswhere = Join-Path ${env:ProgramFiles(x86)} 'Microsoft Visual Studio\Installer\vswhere.exe'
$vs = & $vswhere -latest -products '*' -property installationPath
if ($LASTEXITCODE -ne 0 -or -not $vs) { throw 'Visual Studio installation not found' }
$crt = Get-ChildItem (Join-Path $vs 'VC\Redist\MSVC\*\x64\Microsoft.VC*.CRT') -Directory |
    Sort-Object FullName | Select-Object -Last 1
if (-not $crt) { throw "MSVC x64 CRT redistributable not found under $vs" }
Get-ChildItem -LiteralPath $crt.FullName -File -Filter '*.dll' | Copy-Item -Destination $stage

Copy-Item -LiteralPath (Join-Path $root 'README.md'), (Join-Path $root 'LICENSE'), (Join-Path $root 'VSAFT3_Manual.pptx'), (Join-Path $PSScriptRoot 'INSTALL.md') -Destination $stage
Copy-Item -LiteralPath (Join-Path $root 'Examples') -Destination $stage -Recurse
