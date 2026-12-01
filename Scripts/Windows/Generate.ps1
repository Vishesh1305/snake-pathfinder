. "$PSScriptRoot/Common.ps1"
$msbuild = Get-MSBuild
$action = if ($msbuild -match '[\\/]18[\\/]') { 'vs2026' } else { 'vs2022' }
Push-Location -LiteralPath $Repository
try { Invoke-Checked (Get-Premake) @('--target-arch=x64', $action) } finally { Pop-Location }
