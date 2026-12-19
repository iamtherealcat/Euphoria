[CmdletBinding()]
param(
    [ValidateSet('Debug', 'Release')][string]$Configuration = 'Release',
    [switch]$Test
)
$ErrorActionPreference = 'Stop'
$root = $PSScriptRoot
$vswhere = Join-Path ([Environment]::GetFolderPath('ProgramFilesX86')) 'Microsoft Visual Studio/Installer/vswhere.exe'
if (!(Test-Path -LiteralPath $vswhere)) { throw 'Install Visual Studio 2026 with Desktop development with C++.' }
$msbuild = & $vswhere -latest -products '*' -version '[18.0,19.0)' -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -find 'MSBuild\Current\Bin\MSBuild.exe' | Select-Object -First 1
if (!$msbuild) { throw 'MSBuild and the Visual Studio 2026 x64 C++ toolchain are required.' }
$solution = Join-Path $root 'Euphoria.sln'
function Invoke-ProjectBuild([string]$mode) {
    & $msbuild $solution /nologo /m /verbosity:minimal /p:Platform=x64 "/p:Configuration=$Configuration" "/p:OfflineCheck=$mode"
    if ($LASTEXITCODE) { throw 'MSBuild failed.' }
}
Invoke-ProjectBuild 'false'
$app = Join-Path $root "bin\$Configuration\Euphoria.exe"
Write-Host "Application  $app"
if ($Test) {
    Push-Location -LiteralPath $root
    try {
        Invoke-ProjectBuild 'true'
        & (Join-Path $root "bin\$Configuration\Euphoria.Check.exe")
        if ($LASTEXITCODE) { throw "Check failed with exit code $LASTEXITCODE" }
        Write-Host 'Offline check passed.'
    } finally { Pop-Location }
}
