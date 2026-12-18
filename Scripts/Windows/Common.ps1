$ErrorActionPreference = 'Stop'
$Repository = [IO.Path]::GetFullPath((Join-Path $PSScriptRoot '../..'))
function Get-Premake {
    $local = Join-Path $Repository 'Vendor/premake/premake5.exe'
    if (Test-Path -LiteralPath $local) { return $local }
    $tool = Get-Command premake5 -ErrorAction SilentlyContinue
    if ($tool) { return $tool.Source }
    throw 'Premake missing. Run Scripts/Windows/Setup.ps1 first.'
}
function Get-MSBuild {
    $locator = Join-Path ${env:ProgramFiles(x86)} 'Microsoft Visual Studio/Installer/vswhere.exe'
    if (Test-Path -LiteralPath $locator) {
        $installation = & $locator -latest -products '*' -requires Microsoft.Component.MSBuild -property installationPath
        if ($installation) { return (Join-Path $installation 'MSBuild/Current/Bin/MSBuild.exe') }
    }
    $tool = Get-Command msbuild -ErrorAction SilentlyContinue
    if ($tool) { return $tool.Source }
    throw 'Install Visual Studio with Desktop development with C++.'
}
function Invoke-Checked([string]$Program, [string[]]$Arguments) {
    & $Program @Arguments
    if ($LASTEXITCODE -ne 0) { throw "$Program failed with exit code $LASTEXITCODE" }
}
function Initialize-VSEnvironment {
    # Each launch prepends to PATH; a third launch in one shell left cmd unable to find xcopy.
    if ($env:VSCMD_VER) { return }
    $msbuild = Get-MSBuild
    $installation = [IO.Path]::GetFullPath((Join-Path (Split-Path -Parent $msbuild) '../../..'))
    $developerShell = Join-Path $installation 'Common7/Tools/Launch-VsDevShell.ps1'
    if (Test-Path -LiteralPath $developerShell) {
        & $developerShell -Arch amd64 -HostArch amd64 -SkipAutomaticLocation -NoLogo
    }
}
