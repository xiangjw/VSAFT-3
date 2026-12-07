param([Parameter(Mandatory = $true)][string]$MsiPath)

$ErrorActionPreference = 'Stop'
$version = Get-Content -Raw -LiteralPath (Join-Path $PSScriptRoot '..\version.txt') | ConvertFrom-StringData
$expected = "$($version.MAJOR_VERSION).$($version.MINOR_VERSION).$($version.PATCH_VERSION).0"
$installer = New-Object -ComObject WindowsInstaller.Installer
$database = $installer.OpenDatabase((Resolve-Path -LiteralPath $MsiPath).Path, 0)
$architecture = ($database.SummaryInformation(0).Property(7) -split ';')[0]
if ($architecture -ne 'x64') {
    throw "Expected an x64 MSI, found '$architecture': $MsiPath"
}
$view = $database.OpenView("SELECT Value FROM Property WHERE Property='ProductVersion'")
$view.Execute()
$actual = $view.Fetch().StringData(1)
if ($actual -ne $expected) {
    throw "Expected MSI ProductVersion $expected, found $actual`: $MsiPath"
}
Write-Host "Verified x64 MSI, ProductVersion $actual"
